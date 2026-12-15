/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * I2CSEN$ - physical window driver for the I2C controllers of the sensors of the Lenovo Miix 510-12ISK.
 * Copyright (C) 2026 the ArcaMiix experiment
 *
 * This program is free software; you can redistribute it and/or modify it under the terms of version 2 of the
 * GNU General Public License as published by the Free Software Foundation.
 *
 * The physical windows of the sensor controller are set up once at INIT with PhysToGDTSelector and stay valid for every process.  A program does the I2C transfers
 * itself through the register windows.
 *
 * SAFETY DESIGN
 *  - The physical addresses of the windows are constants; a caller cannot choose another address.
 *  - Register writes are accepted only at the offsets listed in write_allowed().
 *  - The driver has no check that it runs on a Lenovo Miix 510-12ISK: its windows are fixed physical addresses of that
 *    machine, so install it there only.
 *
 * CONFIG.SYS:  DEVICE=C:\I2CSEN.SYS [/V]     (/V prints one line at boot)
 */
#include "mm_os2dd.h"
#include "i2csen.h"

#define MSG_REPLACEMENT_STRING  1178
static struct {
   USHORT id;
   USHORT count;
   PSZ    text;
} gMsg = { MSG_REPLACEMENT_STRING, 1, 0 };
static USHORT g_verbose;

static void say(PSZ s)
{
   gMsg.text = s;
   mm_save_message((void *)&gMsg);
}

/* The only physical memory this driver can touch (see i2csen.h) */
static const ULONG g_phys[SEN_NWIN] = { 0xE00A8000UL, 0xB1743000UL };
static const USHORT g_len[SEN_NWIN] = { 0x1000, 0x1000 };
static USHORT g_sel[SEN_NWIN];
static USHORT g_ready;

/* Writes: window 0 only the PCI Command register (0x04) and the PM control/status register (0x84);
 * window 1 only the DesignWare block (0x00-0xFC) and the LPSS reset register (0x204). */
static USHORT write_allowed(USHORT w, USHORT o)
{
   if (w == SEN_WIN_ECAM0) return o == 0x04 || o == 0x84;
   if (w == SEN_WIN_I2C0)  return o <= 0xFC || o == 0x204;
   return 0;
}

static USHORT sen_ioctl(RP_GENIOCTL FAR *rp)
{
   SEN_REQ FAR *q;
   USHORT w, o;

   if (rp->Category != SEN_CATEGORY)
      return STERR | ERROR_I24_BAD_COMMAND;
   if (rp->ParmLen < sizeof(SEN_REQ))
      return STERR | ERROR_I24_GEN_FAILURE;
   if (mm_dh_verify(SELECTOROF(rp->ParmPacket), sizeof(SEN_REQ), OFFSETOF(rp->ParmPacket), VERIFY_READWRITE))
      return STERR | ERROR_I24_GEN_FAILURE;
   q = (SEN_REQ FAR *)rp->ParmPacket;
   w = q->win;
   o = q->off;

   switch (rp->Function) {
   case SEN_FN_INFO:
      q->val = SEN_MAGIC;
      q->off = SEN_VERSION;
      q->win = SEN_NWIN;
      return 0;
   case SEN_FN_RD32:
      if (!g_ready || w >= SEN_NWIN || o > g_len[w] - 4 || (o & 3))
         return STERR | ERROR_I24_GEN_FAILURE;
      q->val = mm_rd32(g_sel[w], o);
      return 0;
   case SEN_FN_WR32:
      if (!g_ready || w >= SEN_NWIN || (o & 3) || !write_allowed(w, o))
         return STERR | ERROR_I24_GEN_FAILURE;
      mm_wr32(g_sel[w], o, q->val);
      return 0;
   case SEN_FN_WRCMDS:                          /* off = number of command words (1..16); data packet = the words */
      if (!g_ready || o < 1 || o > 16 || rp->DataLen < (USHORT)(o * 4) ||
          mm_dh_verify(SELECTOROF(rp->DataPacket), (USHORT)(o * 4), OFFSETOF(rp->DataPacket), VERIFY_READWRITE))
         return STERR | ERROR_I24_GEN_FAILURE;
      mm_push_cmds(g_sel[SEN_WIN_I2C0], (ULONG FAR *)rp->DataPacket, o);
      return 0;
   }
   return STERR | ERROR_I24_BAD_COMMAND;
}

static void parse_args(PSZ p)
{
   if (!p)
      return;
   while (*p) {
      if (*p == '/' && (p[1] & 0xDF) == 'V')
         g_verbose = 1;
      p++;
   }
}

/* INIT: set the windows up once; they stay valid for the whole session */
static void sen_init(RP_INIT FAR *rp)
{
   USHORT i;

   mm_devhelp = rp->p1.DevHlp;                 /* must precede any DevHelp call */
   parse_args(rp->Args);

   rp->Data1 = 0;
   rp->p1.End.CodeEnd = mm_code_end();         /* keep everything resident */
   rp->p1.End.DataEnd = mm_data_end();

   if (mm_dh_alloc_gdt(g_sel, SEN_NWIN)) {
      say("I2CSEN: not loaded: no GDT selectors.");
      rp->p1.End.CodeEnd = 0;
      rp->p1.End.DataEnd = 0;
      rp->rph.Status |= STDON | STERR | ERROR_I24_GEN_FAILURE;
      return;
   }
   for (i = 0; i < SEN_NWIN; i++) {
      if (mm_dh_phys_to_gdt(g_phys[i], g_len[i], g_sel[i])) {
         say("I2CSEN: not loaded: PhysToGDTSelector failed.");
         rp->p1.End.CodeEnd = 0;
         rp->p1.End.DataEnd = 0;
         rp->rph.Status |= STDON | STERR | ERROR_I24_GEN_FAILURE;
         return;
      }
   }
   g_ready = 1;
   if (g_verbose)
      say("I2CSEN: 2 windows (I2C0, the sensors) ready.");
   rp->rph.Status |= STDON;
}

void __cdecl mm_strategy(RPH FAR *rp)
{
   rp->Status = 0;
   switch (rp->Cmd) {
   case CMD_INIT:
      sen_init((RP_INIT FAR *)rp);
      break;
   case CMD_OPEN:
   case CMD_CLOSE:
      rp->Status = STDON;
      break;
   case CMD_GENIOCTL:
      rp->Status = STDON | sen_ioctl((RP_GENIOCTL FAR *)rp);
      break;
   default:
      rp->Status = STDON | STERR | ERROR_I24_BAD_COMMAND;
      break;
   }
}
