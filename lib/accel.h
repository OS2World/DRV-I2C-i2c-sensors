/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * accel.h - the accelerometer of the Lenovo Miix 510-12ISK (Bosch BMA222E class, I2C0 address 0x18, ACPI BOSC0200)
 * for screen rotation.  Ring 3 library on top of the I2CSEN$ driver (version 0x0100 or later).
 *
 *   accel_open()          power the I2C0 controller up, check it and the chip (chip ID register 0x00)
 *   accel_read(x,y,z)     the three axes as signed counts: 64 counts = 1 g (range +-2 g, 8-bit data)
 *   accel_orientation()   the screen rotation that matches the way the tablet is held, with hysteresis
 *   accel_close()         put the controller back as it was (D3, in reset)
 *
 * Nothing is ever written to the sensor: it keeps the configuration the firmware gave it.
 */
#ifndef ACCEL_H
#define ACCEL_H

/* ACCEL_ROT_n: the tablet has been turned n degrees CLOCKWISE from its natural landscape position (the screen image must be
 * rotated n degrees counter-clockwise to stay upright) */
#define ACCEL_ROT_0    0       /* natural position (landscape, upright) */
#define ACCEL_ROT_90   1
#define ACCEL_ROT_180  2
#define ACCEL_ROT_270  3

int  accel_open(void);                      /* 0 = ok, else see accel_last_error() */
void accel_close(void);
int  accel_read(int *x, int *y, int *z);    /* 0 = ok */
int  accel_orientation(void);               /* ACCEL_ROT_* , or < 0 on error; call it every 100-500 ms */
const char *accel_last_error(void);
unsigned long accel_retries(void);                         /* diagnosis: reads that had to be repeated since open */
const char *accel_last_diag(void);                         /* diagnosis: controller state at the last failed read */
int accel_last_retry(unsigned long *status, unsigned long *rxflr);   /* code of the last repeated read (-1 disable, -2 abort, -3 no data) */

#endif
