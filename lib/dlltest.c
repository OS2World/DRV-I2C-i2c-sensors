/* SPDX-License-Identifier: GPL-2.0-only */
/* dlltest - loads MIIXACC.DLL the way a video driver would and polls the orientation:  dlltest [seconds] */
#define INCL_DOSMODULEMGR
#define INCL_DOSPROCESS
#include <os2.h>
#include <stdio.h>
#include <stdlib.h>
#include "miixacc.h"

int main(int argc, char **argv)
{
    HMODULE hmod;
    CHAR fail[64];
    ULONG rc, secs = argc > 1 ? (ULONG)atol(argv[1]) : 10, i;
    ULONG (_System *pOpen)(void);
    VOID (_System *pClose)(void);
    LONG (_System *pOrient)(void);
    PSZ (_System *pErr)(void);
    LONG last = -2, r;

    rc = DosLoadModule(fail, sizeof fail, "MIIXACC", &hmod);
    if (rc) { printf("DosLoadModule MIIXACC rc %lu (%s)\n", rc, fail); return 1; }
    if (DosQueryProcAddr(hmod, 0, "AccelOpen", (PFN *)&pOpen) || DosQueryProcAddr(hmod, 0, "AccelClose", (PFN *)&pClose) ||
        DosQueryProcAddr(hmod, 0, "AccelOrientation", (PFN *)&pOrient) || DosQueryProcAddr(hmod, 0, "AccelLastError", (PFN *)&pErr)) {
        printf("cannot find the exported functions\n");
        return 1;
    }
    if (pOpen()) { printf("AccelOpen: %s\n", pErr()); return 1; }
    printf("polling %lu s (prints when the rotation changes)\n", secs);
    for (i = 0; i < secs * 4; i++) {
        r = pOrient();
        if (r != last) { printf("rotation %ld\n", r); fflush(stdout); last = r; }
        DosSleep(250);
    }
    pClose();
    DosFreeModule(hmod);
    return 0;
}
