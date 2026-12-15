# Changes

## 0.1.0 (2026-12-14) - first release of DRV-I2C-i2c-sensors

* `I2CSEN.SYS` (device `I2CSEN$`, IOCtl category 0xB4, protocol version 0x0100): register windows of I2C0 (PCI 00:15.0), the sensor bus.
* `MIIXACC.DLL`: `AccelOpen`, `AccelClose`, `AccelRead`, `AccelOrientation`, `AccelLastError` (ring 3, polling) for screen rotation.
* `ACCELTEST.EXE`, `DLLTEST.EXE`: console tests.  (The first version of this code lived in the MIIX-ACCEL experiment, on top of the
  camera driver; it now has its own driver.)
