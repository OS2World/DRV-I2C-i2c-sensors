# Building

Open Watcom 2.0 on ArcaOS; the driver's three assembler files need **NASM**.  Set `WATCOM` (default `C:\WATCOM`).

```
BUILD-ALL
```

`BUILD-ALL.CMD` builds and copies to `bin\`:

| Directory | Result |
|---|---|
| `driver\` | `I2CSEN.SYS` (16-bit: `wcc -bt=os2 -2 -zu -zp1 ...`, NASM for `mm_*.asm`, `wlink` with `i2csen.lnk`) |
| `lib\` | `MIIXACC.DLL` (the library `accel.c` + the exports `miixacc.c`), `ACCELTEST.EXE`, `DLLTEST.EXE` |

* `driver\i2csen.h` is the interface between driver and library; `lib\i2csen.h` is a copy (keep them identical).
* The driver is deliberately tiny: it only maps the register windows of the sensor controller (I2C0) and allows writes at a short
  list of offsets; the I2C transfers are done by the library through those windows.
