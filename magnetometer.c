/*
 * File:   magnetometer.c
 * Author: Sarve
 *
 * Created on April 16, 2026, 12:59 PM
 */


#include "magnetometer.h"
#include "i2c.h"

// Defaulting to HMC5883L (common in student kits). Adjust address/regs if using different sensor.
#define MAG_ADDR  (0x1E << 1)
#define REG_CFGA  0x00
#define REG_CFGB  0x01
#define REG_MODE  0x02
#define REG_DATA  0x03

void mag_init(void) {
    // CFGA: 8-sample avg, 75Hz output rate, normal measurement
    i2c1_start();
    i2c1_send_byte(MAG_ADDR);
    i2c1_send_byte(REG_CFGA);
    i2c1_send_byte(0x70);
    i2c1_stop();

    // CFGB: Gain = 1090 LSB/Gauss (default)
    i2c1_start();
    i2c1_send_byte(MAG_ADDR);
    i2c1_send_byte(REG_CFGB);
    i2c1_send_byte(0x20);
    i2c1_stop();

    // MODE: Continuous measurement
    i2c1_start();
    i2c1_send_byte(MAG_ADDR);
    i2c1_send_byte(REG_MODE);
    i2c1_send_byte(0x00);
    i2c1_stop();
}

bool mag_read(MagData* data) {
    i2c1_start();
    i2c1_send_byte(MAG_ADDR);
    i2c1_send_byte(REG_DATA);
    i2c1_restart();
    i2c1_send_byte(MAG_ADDR | 0x01); // Read mode

    uint8_t buf[6];
    for(int i = 0; i < 6; i++) {
        buf[i] = i2c1_read_byte(i < 5); // ACK first 5 bytes, NACK last
    }
    i2c1_stop();

    // HMC5883L outputs data in X, Z, Y order
    data->x = (buf[0] << 8) | buf[1];
    data->z = (buf[2] << 8) | buf[3];
    data->y = (buf[4] << 8) | buf[5];
    return true;
}
