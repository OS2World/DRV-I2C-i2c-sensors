/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * accel.c - accelerometer access through the I2CSEN$ driver (see accel.h).
 * The I2C0 controller is a Synopsys DesignWare core, driven here with the timing the Miix needs on controllers the firmware
 * does not set up (SDA hold 0x1E, 400 kHz counts 0x80 / 0xA0).
 * Chip registers (Bosch BMA222E / BMC150 family): 0x00 chip ID (0xF8), 0x02..0x07 X, Y, Z (LSB, MSB), read as a burst.
 */
#define INCL_DOSDEVICES
#define INCL_DOSDEVIOCTL
#define INCL_DOSFILEMGR
#define INCL_DOSPROCESS
#define INCL_DOSINFOBLOCKS
#define INCL_DOSMISC
#define INCL_DOSERRORS
#include <os2.h>

#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <stdlib.h>

#include "i2csen.h"
#include "accel.h"

#define IC_CON        0x00
#define IC_TAR        0x04
#define IC_DATA_CMD   0x10
#define IC_FS_HCNT    0x1C
#define IC_FS_LCNT    0x20
#define IC_INTR_MASK  0x30
#define IC_RAW_INTR   0x34
#define IC_RX_TL      0x38
#define IC_TX_TL      0x3C
#define IC_CLR_TXABRT 0x54
#define IC_ENABLE     0x6C
#define IC_STATUS     0x70
#define IC_RXFLR      0x78
#define IC_SDA_HOLD   0x7C
#define IC_ENABLE_ST  0x9C
#define IC_COMP_TYPE  0xFC
#define LPSS_RESETS   0x204

#define CHIP_ADDR     0x18
#define BAR0_EXPECTED 0xB1743000UL

static HFILE hMM;
static char  g_err[160];
static int   g_open, g_pmOff;
static ULONG g_savedCmd, g_savedPm, g_savedResets;

static FILE *g_tr;                                         /* ACCEL_TRACE=file : every step, flushed (to find a hang) */
static void trace(const char *s) { if (g_tr) { fputs(s, g_tr); fputc(10, g_tr); fflush(g_tr); } }

static void seterr(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vsprintf(g_err, fmt, ap);
    va_end(ap);
}

const char *accel_last_error(void) { return g_err; }

/* ---- I2CSEN$ windows ---- */
static ULONG mmr(USHORT win, USHORT off)
{
    SEN_REQ q; ULONG lp = sizeof q, ld = 0, rc;
    char tb[40];

    q.win = win; q.off = off; q.val = 0;
    if (g_tr) { sprintf(tb, "rd %u %X", win, off); trace(tb); }
    rc = DosDevIOCtl(hMM, SEN_CATEGORY, SEN_FN_RD32, &q, sizeof q, &lp, NULL, 0, &ld);
    if (rc) { seterr("read window %u offset 0x%X failed (rc %lu)", win, off, rc); return 0xFFFFFFFFUL; }
    return q.val;
}

static int mmw(USHORT win, USHORT off, ULONG v)
{
    SEN_REQ q; ULONG lp = sizeof q, ld = 0, rc;
    char tb[48];

    q.win = win; q.off = off; q.val = v;
    if (g_tr) { sprintf(tb, "wr %u %X = %lX", win, off, v); trace(tb); }
    rc = DosDevIOCtl(hMM, SEN_CATEGORY, SEN_FN_WR32, &q, sizeof q, &lp, NULL, 0, &ld);
    if (rc) { seterr("write window %u offset 0x%X failed (rc %lu)", win, off, rc); return -1; }
    return 0;
}

static ULONG cfgRd(ULONG off) { return mmr(SEN_WIN_ECAM0, (USHORT)off); }
static void  cfgWr(ULONG off, ULONG v) { mmw(SEN_WIN_ECAM0, (USHORT)off, v); (void)cfgRd(0); }
static ULONG ir(ULONG off) { return mmr(SEN_WIN_I2C0, (USHORT)off); }
static int   iw(ULONG off, ULONG v) { if (mmw(SEN_WIN_I2C0, (USHORT)off, v)) return -1; (void)ir(IC_ENABLE_ST); return 0; }

static ULONG nowMs(void)
{
    ULONG t = 0;

    DosQuerySysInfo(QSV_MS_COUNT, QSV_MS_COUNT, &t, sizeof t);
    return t;
}

/* DosSleep(1) sleeps a whole 32 ms timer tick: the waits below poll with DosSleep(0) and give up after a few ms (a transfer takes ~1 ms) */
static int waitDisabled(void)
{
    ULONG t0 = nowMs();

    while (nowMs() - t0 < 40UL) { if (!(ir(IC_ENABLE_ST) & 1)) return 0; DosSleep(0); }
    return -1;
}

/* ---- one transfer: write the register number, restart, read n bytes ----
 * The controller ends a transfer when its command queue runs empty, so all the commands of a transfer must reach it without gaps
 * (a transfer cut short shows up as fewer bytes than asked for; it got much more frequent while the machine was busy).
 * I2CSEN$ 0x0101 and later hands all commands over in one driver call with interrupts off (SEN_FN_WRCMDS).  With an older driver
 * every command is one slow driver call; then the pushing runs at time-critical priority with thread switching blocked, which helps a
 * lot but cannot stop a hardware interrupt, so a cut transfer is repeated by accel_read(). */
static ULONG g_retries, g_lastStatus, g_lastRxflr;
static int g_lastCode;
static char g_diag[240];                                    /* the state of the controller at the last failed read */
static ULONG g_savedPri;
static unsigned g_drvver;                                   /* version of I2CSEN$ */

static void pushBegin(void)
{
    PTIB ptib;
    PPIB ppib;

    DosGetInfoBlocks(&ptib, &ppib);
    g_savedPri = ptib->tib_ptib2->tib2_ulpri;
    DosEnterCritSec();
    DosSetPriority(PRTYS_THREAD, PRTYC_TIMECRITICAL, 0, 0);
}

static void pushEnd(void)
{
    DosSetPriority(PRTYS_THREAD, (ULONG)((g_savedPri >> 8) & 0xFF), (LONG)(signed char)(g_savedPri & 0xFF), 0);
    DosExitCritSec();
}

static int chipRead(int reg, int n, UCHAR *buf)
{
    int i;
    ULONG t0;

    iw(IC_ENABLE, 0);
    if (waitDisabled()) { g_lastStatus = ir(IC_STATUS); return -1; }
    iw(IC_TAR, CHIP_ADDR);                                 /* also clears the 10-bit address mode bit */
    iw(IC_ENABLE, 1);
    (void)ir(IC_CLR_TXABRT);
    if (g_drvver >= 0x0101) {                              /* all commands in one go, interrupts off */
        ULONG cmds[12], pl, dl;
        SEN_REQ pq;

        if (n > 11) return -4;
        cmds[0] = (ULONG)reg;
        for (i = 0; i < n; i++) cmds[i + 1] = 0x100UL | (i == 0 ? 0x400UL : 0) | (i == n - 1 ? 0x200UL : 0);
        pq.win = SEN_WIN_I2C0; pq.off = (USHORT)(n + 1); pq.val = 0;
        pl = sizeof pq; dl = (ULONG)(n + 1) * 4UL;
        if (DosDevIOCtl(hMM, SEN_CATEGORY, SEN_FN_WRCMDS, &pq, sizeof pq, &pl, cmds, dl, &dl)) return -5;
    } else {                                               /* older driver: one call per command, as fast as possible */
        pushBegin();
        mmw(SEN_WIN_I2C0, IC_DATA_CMD, (ULONG)reg);
        for (i = 0; i < n; i++)
            mmw(SEN_WIN_I2C0, IC_DATA_CMD, 0x100UL | (i == 0 ? 0x400UL : 0) | (i == n - 1 ? 0x200UL : 0));
        pushEnd();
    }
    t0 = nowMs();
    for (;;) {
        if (ir(IC_RAW_INTR) & 0x40) { (void)ir(IC_CLR_TXABRT); return -2; }
        if (ir(IC_RXFLR) >= (ULONG)n) break;
        if (nowMs() - t0 > 40UL) {
            g_lastStatus = ir(IC_STATUS); g_lastRxflr = ir(IC_RXFLR);
            sprintf(g_diag, "no data: STATUS %lX RXFLR %lu TXFLR %lu RAW %lX ABRT %lX ENABLE %lX/%lX CON %lX TAR %lX SDA_HOLD %lX n=%d",
                    g_lastStatus, g_lastRxflr, ir(0x74), ir(IC_RAW_INTR), ir(0x80), ir(IC_ENABLE), ir(IC_ENABLE_ST), ir(IC_CON), ir(IC_TAR), ir(IC_SDA_HOLD), n);
            return -3;
        }
        DosSleep(0);
    }
    for (i = 0; i < n; i++) buf[i] = (UCHAR)(ir(IC_DATA_CMD) & 0xFF);
    return 0;
}

static void i2cInit(void)
{
    iw(IC_ENABLE, 0);
    waitDisabled();
    iw(IC_CON, 0x65);                                        /* master, fast speed, restart enable, slave disabled */
    iw(IC_FS_HCNT, 0x80);                                    /* 400 kHz */
    iw(IC_FS_LCNT, 0xA0);
    iw(IC_SDA_HOLD, 0x1E);                                   /* the firmware leaves 1 here: every transfer then fails with arbitration lost */
    iw(IC_INTR_MASK, 0);
    iw(IC_RX_TL, 0);
    iw(IC_TX_TL, 0);
}

static void powerDown(void)
{
    iw(IC_ENABLE, 0);
    if (!(g_savedResets & 3)) iw(LPSS_RESETS, 0);            /* it was in reset when we came: put it back */
    cfgWr(0x04, g_savedCmd & 0xFFFF);
    if (g_pmOff) cfgWr((ULONG)g_pmOff + 4, g_savedPm & 0xFFFF);
}

int accel_open(void)
{
    ULONG action, rc, cmd, pm, bar, c;
    SEN_REQ q; ULONG lp = sizeof q, ld = 0;
    UCHAR id;
    int guard = 0, t;

    g_err[0] = 0;
    if (g_open) return 0;
    if (!g_tr && getenv("ACCEL_TRACE")) g_tr = fopen(getenv("ACCEL_TRACE"), "w");
    rc = DosOpen("I2CSEN$", &hMM, &action, 0, 0, OPEN_ACTION_OPEN_IF_EXISTS,
                 OPEN_ACCESS_READWRITE | OPEN_SHARE_DENYNONE | OPEN_FLAGS_FAIL_ON_ERROR, NULL);
    if (rc) { seterr("cannot open I2CSEN$ (rc %lu): is DEVICE=C:\\I2CSEN.SYS in CONFIG.SYS?", rc); return -1; }
    q.win = 0; q.off = 0; q.val = 0;
    rc = DosDevIOCtl(hMM, SEN_CATEGORY, SEN_FN_INFO, &q, sizeof q, &lp, NULL, 0, &ld);
    if (rc || q.val != SEN_MAGIC) { seterr("I2CSEN$ does not answer (rc %lu)", rc); goto fail; }
    if (q.off < 0x0100) { seterr("I2CSEN$ is too old (version 0x%04X, need 0x0100)", q.off); goto fail; }
    g_drvver = q.off;

    if (cfgRd(0) != 0x9D608086UL) { seterr("00:15.0 is not the expected Serial IO I2C controller (id 0x%08lX)", cfgRd(0)); goto fail; }
    bar = cfgRd(0x10) & 0xFFFFFFF0UL;
    if (bar != BAR0_EXPECTED) { seterr("I2C0 BAR0 is 0x%08lX, expected 0x%08lX", bar, BAR0_EXPECTED); goto fail; }
    cmd = cfgRd(4) & 0xFFFF;
    g_pmOff = 0;
    if (cfgRd(4) & 0x00100000UL) {                          /* capability list: find power management */
        c = cfgRd(0x34) & 0xFC;
        while (c && guard++ < 24) {
            ULONG w = cfgRd(c);

            if ((w & 0xFF) == 0x01) { g_pmOff = (int)c; break; }
            c = (w >> 8) & 0xFC;
        }
    }
    if (!g_pmOff) { seterr("I2C0 has no power management capability"); goto fail; }
    pm = cfgRd((ULONG)g_pmOff + 4) & 0xFFFF;
    g_savedCmd = cmd; g_savedPm = pm;
    g_savedResets = 0;

    if (pm & 3) { cfgWr((ULONG)g_pmOff + 4, pm & 0xFFFF7FFCUL); DosSleep(10); }       /* D0 */
    cfgWr(0x04, (cmd & 0xFFFF) | 0x0006);                                              /* memory + bus master */
    g_savedResets = ir(LPSS_RESETS);
    if (!(g_savedResets & 3)) { iw(LPSS_RESETS, 3); DosSleep(10); }
    if (ir(IC_COMP_TYPE) != 0x44570140UL) { seterr("I2C0 does not answer as a DesignWare I2C (type 0x%lX)", ir(IC_COMP_TYPE)); powerDown(); goto fail; }

    i2cInit();
    t = chipRead(0x00, 1, &id);
    if (t) { seterr("the accelerometer at 0x%02X did not answer (%d)", CHIP_ADDR, t); powerDown(); goto fail; }
    if (id < 0xF8 || id > 0xFB) { seterr("unexpected chip ID 0x%02X (expected the Bosch 0xF8..0xFB family)", id); powerDown(); goto fail; }
    g_open = 1;
    return 0;

fail:
    DosClose(hMM);
    hMM = 0;
    return -1;
}

void accel_close(void)
{
    if (!g_open) return;
    powerDown();
    DosClose(hMM);
    hMM = 0;
    g_open = 0;
}

int accel_read(int *x, int *y, int *z)
{
    UCHAR b[6];
    int rc;

    if (!g_open) { seterr("the accelerometer is not open"); return -1; }
    rc = chipRead(0x02, 6, b);
    if (rc) { g_retries++; g_lastCode = rc; i2cInit(); rc = chipRead(0x02, 6, b); }   /* one retry after re-initialising the controller */
    if (rc) { seterr("reading the accelerometer failed (%d)", rc); return -1; }
    *x = (signed char)b[1];                                  /* the MSB registers: 8 bit, 64 counts = 1 g */
    *y = (signed char)b[3];
    *z = (signed char)b[5];
    return 0;
}

/* ---- orientation ----
 * Axis mapping measured on the tablet (2026-12-14): turning it clockwise in 90 degree steps from the natural landscape position,
 * gravity goes +X -> -Y -> -X -> +Y (about 55 counts on the axis in the screen plane).  ACCEL_ROT_n is the angle the TABLET was
 * turned clockwise from natural; to keep the picture upright the screen image must be rotated counter-clockwise by the same angle.
 * The dominant axis in the screen plane says which edge is down.  Hysteresis: a new orientation needs its axis to be at least
 * 30 counts (0.47 g) and 16 counts stronger than the other one, and to be seen on 2 reads in a row; a tablet lying flat
 * (|z| above 52 counts, 0.8 g) keeps the last orientation. */
static int g_rot = ACCEL_ROT_0;
static int g_cand = -1, g_candN;

int accel_orientation(void)
{
    int x, y, z, ax, ay, cand;

    if (accel_read(&x, &y, &z)) return -1;
    ax = x < 0 ? -x : x; ay = y < 0 ? -y : y;
    if ((z < 0 ? -z : z) > 52) { g_cand = -1; return g_rot; }                  /* flat */
    if (ax >= ay + 16 && ax >= 30)      cand = (x > 0) ? ACCEL_ROT_0 : ACCEL_ROT_180;
    else if (ay >= ax + 16 && ay >= 30) cand = (y < 0) ? ACCEL_ROT_90 : ACCEL_ROT_270;
    else { g_cand = -1; return g_rot; }                                        /* undecided: keep */
    if (cand == g_rot) { g_cand = -1; return g_rot; }
    if (cand == g_cand) { if (++g_candN >= 2) { g_rot = cand; g_cand = -1; } }
    else { g_cand = cand; g_candN = 1; }
    return g_rot;
}

/* statistics for diagnosis: how often a read had to be repeated, the failure code, controller STATUS / RXFLR at that moment */
unsigned long accel_retries(void) { return g_retries; }
int accel_last_retry(unsigned long *status, unsigned long *rxflr) { *status = g_lastStatus; *rxflr = g_lastRxflr; return g_lastCode; }

const char *accel_last_diag(void) { return g_diag; }
