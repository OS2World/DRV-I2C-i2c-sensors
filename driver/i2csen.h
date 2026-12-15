/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * i2csen.h - IOCtl protocol of I2CSEN$ (shared by the driver and its programs).
 *
 * I2CSEN$ maps fixed 4 KB physical windows of the I2C controllers that carry the SENSORS of the Lenovo Miix 510-12ISK
 * (Skylake-LP) at boot and gives 32-bit read/write access to them through DosDevIOCtl category 0xB4.  Nothing else can be
 * reached: the addresses are compiled into the driver, and writes are limited to the offsets listed in i2csen.c.
 *
 * Which controller belongs to which driver (one owner per controller):
 *     I2C0  (PCI 00:15.0)   sensors   I2CSEN$   (accelerometer BOSC0200 at 0x18)
 *     I2C1  (PCI 00:15.1)   I2C-HID   I2CTP.SYS (touch screen at 0x0A)
 *     I2C2  (PCI 00:15.2)   cameras   I2CCAM$   (sensors OV2680 0x10 / OV5648 0x36, lens motor 0x0C)
 *     I2C3  (PCI 00:15.3)   unused so far
 *
 *   window 0  0xE00A8000  PCI config space (ECAM) of 00:15.0, Serial IO I2C #0: Command and PM registers only
 *   window 1  0xB1743000  BAR0 of that controller (DesignWare I2C + LPSS private registers)
 */
#ifndef I2CSEN_H
#define I2CSEN_H

#define SEN_CATEGORY  0xB4
#define SEN_FN_INFO   1          /* val = SEN_MAGIC, off = SEN_VERSION, win = number of windows */
#define SEN_FN_RD32   2          /* in: win, off      out: val */
#define SEN_FN_WR32   3          /* in: win, off, val */

#define SEN_NWIN      2
#define SEN_WIN_ECAM0 0
#define SEN_WIN_I2C0  1

#define SEN_MAGIC     0x314E4553UL      /* "SEN1" */
#define SEN_VERSION   0x0100

#pragma pack(push, 1)
typedef struct {
   unsigned short win;
   unsigned short off;
   unsigned long  val;
} SEN_REQ;                                 /* 8 bytes; the parameter packet of every call */
#pragma pack(pop)

#endif
