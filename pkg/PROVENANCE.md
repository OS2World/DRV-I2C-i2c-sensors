# Provenance

License: **GPL-2.0-only** (see `COPYING`); every source file carries an SPDX line.

* All code is original work for this project.  `I2CSEN.SYS` is written from the IBM Physical Device Driver Reference (strategy
  commands, INIT, generic IOCtl, DevHelp AllocGDTSelector / PhysToGDTSelector / VerifyAccess / Save_Message); its OS/2 header
  and assembler stubs follow the pattern of our camera and RTL88EU drivers (same project family, GPL-2.0).
* **Facts** used, taken from public sources: the register map of the Bosch BMA222E / BMC150-family accelerometer (chip ID register
  0x00 = 0xF8, data registers 0x02..0x07, default range +-2 g) as listed in the Linux driver `drivers/iio/accel/bmc150-accel-core.c`
  (GPL-2.0); the DesignWare I2C register layout (Linux `i2c-designware-*`).  The I2C address, bus and controller come from the
  machine's own ACPI tables.
* **Found by measurement on the Miix**: on I2C controllers the firmware does not use, the DesignWare SDA hold register (0x7C) is 1 and
  every transfer ends with "arbitration lost" until it is set to 0x1E; the axis directions (gravity goes +X, -Y, -X, +Y while the
  tablet is turned clockwise in 90 degree steps).

Nothing was copied from, or reverse engineered out of, any proprietary driver.
