# DRV-I2C-i2c-sensors 0.1.1 - sensors of the Lenovo Miix 510-12ISK on ArcaOS

An ArcaOS driver and a ring-3 library for the I2C **sensors** of the Lenovo Miix 510-12ISK, starting with the accelerometer for
**screen rotation**.  License GPL-2.0-only.  Source code is included in `src\`.

## What it is

The Miix 510 has a 3-axis accelerometer (ACPI `BOSC0200`, a Bosch BMA222E-class chip, chip ID register 0x00 = 0xF8) on I2C0, 7-bit
address 0x18.  There is **no gyroscope** on any I2C bus; the direction of gravity is all that screen rotation needs.

* `I2CSEN.SYS` (device `I2CSEN$`): a tiny boot driver that maps the register windows of I2C0 and allows writes only at a short list
  of offsets.  It does **not** check what machine it runs on: install it on the Miix only.
* `MIIXACC.DLL`: the ring-3 library.  It powers I2C0 up, does the I2C transfers through the driver's windows, reads the sensor
  (nothing is ever written to the sensor: it keeps the firmware's setting, +-2 g, 64 counts = 1 g) and works out the orientation.

## Install

1. Unzip, open a command window in the folder, run `INSTALL` (asks first; `INSTALL /Y` does not).  It copies `I2CSEN.SYS` to the
   boot drive, adds `DEVICE=C:\I2CSEN.SYS` to CONFIG.SYS (the old file is saved as `CONFIG.SEN`) and copies the DLL and the test
   programs to `C:\I2CSEN`.
2. Restart.  Test with `cd \I2CSEN` and `acceltest 40 250`: turn the tablet and watch the `rotation` value.

`UNINSTALL` removes everything again.

**If the computer does not start:** press **Alt+F1** at the boot logo, open the command prompt and run
`copy C:\CONFIG.SEN C:\CONFIG.SYS` (or put `REM` in front of the `DEVICE=C:\I2CSEN.SYS` line), then restart.

## Interface for a video driver (ring 3, poll)

```
ULONG _System AccelOpen(void);                 /* 0 = ok */
VOID  _System AccelClose(void);
ULONG _System AccelRead(LONG *x, LONG *y, LONG *z);   /* raw counts, 64 = 1 g */
LONG  _System AccelOrientation(void);          /* 0, 90, 180, 270; -1 = error */
PSZ   _System AccelLastError(void);
```

`AccelOrientation()` returns how many degrees the **tablet** has been turned **clockwise** from its natural landscape position; to keep
the picture upright, rotate the screen image the same angle **counter-clockwise**.  Call it every 100-500 ms.  It has hysteresis (a
new orientation must be seen on two reads in a row, and a tablet lying flat keeps the last orientation).  Load it with
`DosLoadModule` (full path, or the directory on LIBPATH) and `DosQueryProcAddr` - see `src\lib\dlltest.c` - or link by name.  Only one
process should poll: open it in your driver DLL or a small daemon and share the answer.

Measured axes: turning the tablet clockwise in 90 degree steps from natural landscape, gravity goes +X -> -Y -> -X -> +Y (about 55
counts on the axis in the screen plane).

## Which controller belongs to which driver

One driver owns each I2C controller; two drivers must not drive the same one.  This project owns **I2C0** (PCI 00:15.0, the sensor
bus).  The other controllers of the Lenovo Miix 510-12ISK belong to other drivers (the touch screen, the cameras) and are not touched
here.

## Notes for the maintainer

* On I2C controllers the firmware does not use (I2C0, I2C2, I2C3) `IC_SDA_HOLD` (0x7C) is 1 and every transfer fails with "arbitration
  lost" (TX_ABRT 0x1000); `accel.c` sets 0x1E and the 400 kHz counts 0x80 / 0xA0.
* **The controller ends a transfer when its command queue runs empty**, so all the commands of one read must reach it without gaps.
  Pushing them one slow driver call at a time cut about 0.5 % of the 6-byte reads short on an idle machine and nearly every read while the
  machine was busy (camera streaming).  `I2CSEN.SYS` 0x0101 therefore has `SEN_FN_WRCMDS`: one call that writes all commands with interrupts
  off (`mm_push_cmds` in `mm_lib.asm`, no read-back: reading `IC_DATA_CMD` would remove a received byte); the library uses it
  automatically.  With an older driver the library falls back to one call per command at time-critical priority, which helps a lot but
  cannot stop an interrupt.  `accel_read` repeats a cut read once after re-initialising the controller (`accel_retries()` counts them,
  `accel_last_diag()` shows the controller state at the failure).  With the new driver 648 reads under camera load all succeeded.
* Do not use `DosSleep(1)` as a poll delay: it sleeps a whole 32 ms timer tick.
* Set `ACCEL_TRACE=file` in the environment for a step-by-step log of every register access.

## Build

See `src\BUILD.md` (Open Watcom 2, NASM); `src\BUILD-ALL.CMD` builds everything.  License: GPL-2.0-only (`COPYING`); see `PROVENANCE.md`.
