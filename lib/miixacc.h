/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * miixacc.h - MIIXACC.DLL: the Lenovo Miix 510-12ISK accelerometer for screen rotation (ring 3).  Needs I2CSEN.SYS 0x0100+.
 * All functions are _System (OS/2 system linkage) and may be loaded with DosLoadModule / DosQueryProcAddr or linked by name.
 *
 *   ULONG _System AccelOpen(void);                     0 = ok, else 1 (see AccelLastError)
 *   VOID  _System AccelClose(void);
 *   ULONG _System AccelRead(LONG *x, LONG *y, LONG *z);  0 = ok; signed counts, 64 = 1 g
 *   LONG  _System AccelOrientation(void);              0, 90, 180, 270 = degrees the TABLET is turned CLOCKWISE from its natural
 *                                                      landscape position (rotate the screen image the same angle COUNTER-clockwise);
 *                                                      -1 = error.  Call it every 100-500 ms; it has hysteresis (2 reads in a row).
 *   PSZ   _System AccelLastError(void);                text of the last error
 * One process at a time should poll: open it in one place (a daemon or your driver DLL) and share the answer.
 */
#ifndef MIIXACC_H
#define MIIXACC_H
#define INCL_DOSDEVICES
#include <os2.h>
ULONG _System AccelOpen(void);
VOID  _System AccelClose(void);
ULONG _System AccelRead(LONG *x, LONG *y, LONG *z);
LONG  _System AccelOrientation(void);
PSZ   _System AccelLastError(void);
#endif
