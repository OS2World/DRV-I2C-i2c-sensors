/* SPDX-License-Identifier: GPL-2.0-only */
/* acceltest - prints the accelerometer axes and the orientation:  acceltest [seconds [ms between reads]] */
#define INCL_DOSPROCESS
#define INCL_DOSMISC
#include <os2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "accel.h"

static ULONG nowMsT(void) { ULONG t = 0; DosQuerySysInfo(QSV_MS_COUNT, QSV_MS_COUNT, &t, sizeof t); return t; }

int main(int argc, char **argv)
{
    long secs = 20, ms = 250, n, i;
    ULONG t0 = 0, tn = 0;
    int x, y, z, rot;
    static const char *name[4] = { "0", "90", "180", "270" };

    int beep = 0;
    unsigned long lastRetries = 0;

    if (argc > 3 && argv[3][0] == 'b') beep = 1;       /* acceltest secs ms b : a beep at the start and every 10 s (to mark positions) */
    if (argc > 1) secs = atol(argv[1]);
    if (argc > 2) ms = atol(argv[2]);
    if (accel_open()) { printf("accel_open: %s\n", accel_last_error()); return 1; }
    printf("accelerometer found. 64 counts = 1 g.  Turn the tablet; Ctrl+C to stop.\n");
    n = secs * 1000L / ms;
    DosQuerySysInfo(QSV_MS_COUNT, QSV_MS_COUNT, &t0, sizeof t0);
    for (i = 0; i < n; i++) {
        if (beep && ((i * ms) % 10000) < ms) DosBeep(1200, 250);
        if (accel_read(&x, &y, &z)) { printf("read: %s\n", accel_last_error()); break; }
        rot = accel_orientation();
        if (accel_retries() != lastRetries) { lastRetries = accel_retries(); printf("   >>> repeated read #%lu at %lu ms: %s\n", lastRetries, (unsigned long)(nowMsT() - t0), accel_last_diag()); }
        DosQuerySysInfo(QSV_MS_COUNT, QSV_MS_COUNT, &tn, sizeof tn);
        printf("t %4ld.%ld  x %4d  y %4d  z %4d   rotation %s   (real %lu ms)\n", (i * ms) / 1000, ((i * ms) % 1000) / 100, x, y, z, rot >= 0 ? name[rot] : "?", tn - t0);
        fflush(stdout);
        DosSleep((ULONG)ms);
    }
    {
        unsigned long st = 0, rx = 0;
        int code = accel_last_retry(&st, &rx);

        printf("reads repeated: %lu (last failure code %d, controller STATUS %lX RXFLR %lu)\n", accel_retries(), code, st, rx);
    }
    accel_close();
    return 0;
}
