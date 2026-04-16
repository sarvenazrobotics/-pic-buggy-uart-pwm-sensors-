/*
 * File:   pwm.c
 * Author: Sarvenaz
 *
 * Created on April 16, 2026, 11:50 AM
 */


#include "xc.h"
#include "pwm.h"

void pwm_init(void) {
    // --- 1. Configure Timer 2 for 10 kHz PWM ---
    // Stop Timer
    T2CONbits.TON = 0;
    
    // Source: Internal Fcy (70 MHz)
    T2CONbits.TCS = 0;
    
    // Prescaler: 1:1
    T2CONbits.TCKPS = 0;
    
    // Period Calculation:
    // PR2 = (Fcy / Fpwm) - 1
    // PR2 = (70,000,000 / 10,000) - 1 = 6999
    PR2 = 6999; 
    TMR2 = 0;
    
    // Enable Timer 2 (This clock drives the PWM hardware)
    T2CONbits.TON = 1;

    // --- 2. Configure Output Compare Modules (OC1 - OC4) ---
    // Mode 6 (0x0006): PWM Mode without Fault protection
    // SyncSel (0x001F): Self-sync (update duty cycle at period match)
    
    // OC1 -> RD1 (Left Backward)
    OC1CON1 = 0x0006;
    OC1CON2 = 0x001F;
    OC1R = 0;     // Match register (unused in Mode 6, usually 0)
    OC1RS = 0;    // Initial Duty Cycle (0%)

    // OC2 -> RD2 (Left Forward)
    OC2CON1 = 0x0006;
    OC2CON2 = 0x001F;
    OC2R = 0;
    OC2RS = 0;

    // OC3 -> RD3 (Right Backward)
    OC3CON1 = 0x0006;
    OC3CON2 = 0x001F;
    OC3R = 0;
    OC3RS = 0;

    // OC4 -> RD4 (Right Forward)
    OC4CON1 = 0x0006;
    OC4CON2 = 0x001F;
    OC4R = 0;
    OC4RS = 0;
}

void pwm_set_motors(int16_t left_pwm, int16_t right_pwm) {
    // Use 32-bit math to prevent overflow during multiplication
    uint32_t duty;
    uint16_t max_duty = PR2; // 6999

    // ? Left Motor Control ??
    if (left_pwm > 0) {
        // FORWARD: RD2 = PWM, RD1 = 0
        duty = ((uint32_t)left_pwm * max_duty) / 100;
        OC2RS = (uint16_t)duty;
        OC1RS = 0;
    } else if (left_pwm < 0) {
        // BACKWARD: RD1 = PWM, RD2 = 0
        duty = ((uint32_t)(-left_pwm) * max_duty) / 100;
        OC1RS = (uint16_t)duty;
        OC2RS = 0;
    } else {
        // STOP
        OC1RS = 0;
        OC2RS = 0;
    }

    // ?? Right Motor Control ??
    if (right_pwm > 0) {
        // FORWARD: RD4 = PWM, RD3 = 0
        duty = ((uint32_t)right_pwm * max_duty) / 100;
        OC4RS = (uint16_t)duty;
        OC3RS = 0;
    } else if (right_pwm < 0) {
        // BACKWARD: RD3 = PWM, RD4 = 0
        duty = ((uint32_t)(-right_pwm) * max_duty) / 100;
        OC3RS = (uint16_t)duty;
        OC4RS = 0;
    } else {
        // STOP
        OC3RS = 0;
        OC4RS = 0;
    }
}