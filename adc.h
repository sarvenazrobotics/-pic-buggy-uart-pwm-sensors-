/* 
 * File:   adc.h
 * Author: Sarvenaz
 *
 * Created on April 16, 2026, 11:48 AM
 */

#ifndef ADC_H
#define ADC_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

void adc_init(void);
uint16_t adc_read_battery_raw(void);   // Returns 12-bit value from AN11
uint16_t adc_read_ir_raw(void);        // Returns 12-bit value from AN15
void ir_sensor_enable(bool enable);    // Controls digital pin RB9/RA3

// Conversion utilities (call after reading raw values)
float adc_raw_to_battery_volts(uint16_t raw);
uint16_t adc_raw_to_distance_cm(uint16_t raw);

#endif // ADC_H
