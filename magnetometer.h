/* 
 * File:   magnetometer.h
 * Author: Sarve
 *
 * Created on April 16, 2026, 12:58 PM
 */

#ifndef MAGNETOMETER_H
#define MAGNETOMETER_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    int16_t x;
    int16_t y;
    int16_t z;
} MagData;

void mag_init(void);
bool mag_read(MagData* data);

#endif // MAGNETOMETER_H

