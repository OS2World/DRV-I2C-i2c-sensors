# Changes

## 0.1.1 (2026-12-14)

* `I2CSEN.SYS` 0x0101: new IOCtl `SEN_FN_WRCMDS` writes all commands of an I2C transfer to the controller in one call, interrupts off, no
  read-back.  Fixes reads that were cut short (3-5 of 6 bytes), which happened in about 0.5 % of the reads on an idle machine and in
  nearly every read while the machine was busy (reported by the video-driver side after 40-100 s of polling).
* `MIIXACC.DLL`: uses it when the driver has it; with an older driver it pushes the commands at time-critical priority.  Waits are
  bounded (a few ms) instead of up to 3 s.  New diagnostics `accel_retries()` / `accel_last_diag()`; `ACCEL_TRACE=file` logs every register access.

## 0.1.0 (2026-12-14) - first release of DRV-I2C-i2c-sensors

* `I2CSEN.SYS` (device `I2CSEN$`, IOCtl category 0xB4, protocol version 0x0100): register windows of I2C0 (PCI 00:15.0), the sensor bus.
* `MIIXACC.DLL`: `AccelOpen`, `AccelClose`, `AccelRead`, `AccelOrientation`, `AccelLastError` (ring 3, polling) for screen rotation.
* `ACCELTEST.EXE`, `DLLTEST.EXE`: console tests.  (The first version of this code was the MIIX-ACCEL experiment.)
