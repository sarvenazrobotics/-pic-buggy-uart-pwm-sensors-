/*
 * File:   adc.c
 * Author: Sarvenaz
 *
 * Created on April 16, 2026, 11:50 AM
 */


#define FCY 70000000UL  // Must be defined before libpic30.h
#include <libpic30.h>
#include "adc.h"

void adc_init(void) {
    // AD1CON1: 12-bit mode, manual sampling start, manual conversion trigger
    AD1CON1 = 0x0004; // SAMP=0, ASAM=0, SSRC=000 (GP Timer/Manual), AD12B=1, FORM=0 (Integer)
    AD1CON2 = 0x0000; // AVDD/AVSS ref, 1 sample per int, no scanning
    AD1CON3 = 0x0001; // ADCS=01 -> Tad = 2*Tcy ? 28ns (safe for 12-bit)
    AD1CHS0 = 0x0000; // Default channel AN0
    
    // Configure pins as analog
     // AN15 = IR Sensor (Analog)// Then enable ONLY AN11 (battery) and AN15 (IR) as analog
    ANSELA |= (1 << 11);  // AN11 = Battery (Analog)
    ANSELA |= (1 << 15);  // AN15 = IR Sensor (Analog)
    
    // Clear interrupt flag & enable module
    IFS0bits.AD1IF = 0;
    AD1CON1bits.ADON = 1;
}

// Generic channel reader
static uint16_t adc_read_channel(uint8_t ch) {
    AD1CHS0 = ch;              // Select channel
    AD1CON1bits.SAMP = 1;      // Start sampling
    __delay_us(10);            // Acquisition time (~10µs sufficient for high-impedance divider)
    AD1CON1bits.SAMP = 0;      // End sampling -> Start conversion
    while(!AD1CON1bits.DONE);  // Wait for conversion
    return ADC1BUF0;           // Return result
}

uint16_t adc_read_battery_raw(void) { return adc_read_channel(11); }
uint16_t adc_read_ir_raw(void)    { return adc_read_channel(15); }

void ir_sensor_enable(bool enable) {
    // Using RB9 as specified. Change to RA3 if your board routes it there.
    LATBbits.LATB9 = enable ? 1 : 0;
}

float adc_raw_to_battery_volts(uint16_t raw) {
    // Voltage divider: 200k (top) / 100k (bottom) -> V_batt = V_AN11 * 3
    // 12-bit ADC ref = 3.3V (Vdd)
    return ((float)raw / 4095.0f) * 3.3f * 3.0f;
}

uint16_t adc_raw_to_distance_cm(uint16_t raw) {
    // IR sensors are highly non-linear. This is a linear approximation placeholder.
    // Replace with sensor-specific lookup table or equation if precise cm is required.
    if (raw < 10) return 999; // Out of range
    uint32_t dist = ((uint32_t)raw * 200UL) / 4095UL;
    return (uint16_t)dist;
}
