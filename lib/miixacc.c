/* SPDX-License-Identifier: GPL-2.0-only */
/* miixacc.c - the exported functions of MIIXACC.DLL: thin wrappers around accel.c */
#define INCL_DOSDEVICES
#include <os2.h>
#include "accel.h"
#include "miixacc.h"

ULONG _System AccelOpen(void) { return accel_open() ? 1UL : 0UL; }
VOID  _System AccelClose(void) { accel_close(); }
ULONG _System AccelRead(LONG *x, LONG *y, LONG *z)
{
    int a, b, c;

    if (accel_read(&a, &b, &c)) return 1UL;
    *x = a; *y = b; *z = c;
    return 0UL;
}
LONG _System AccelOrientation(void)
{
    int r = accel_orientation();

    return r < 0 ? -1L : (LONG)(r * 90);
}
PSZ _System AccelLastError(void) { return (PSZ)accel_last_error(); }
