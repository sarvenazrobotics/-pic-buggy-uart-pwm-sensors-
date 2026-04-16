/*
 * File:   timers.c
 * Author: Sarve
 *
 * Created on April 16, 2026, 11:51 AM
 */


#include "timers.h"
#include <libpic30.h>

// Volatile flags (accessible from main loop and ISRs)
volatile bool timer_1kHz_flag = false;
volatile bool timer_10Hz_flag = false;
volatile bool timer_1Hz_flag = false;

// Software counter for 1 Hz derivation from 10 Hz
static volatile uint8_t tick_10Hz_count = 0;

// Millisecond counter (incremented in 1 kHz ISR)
static volatile uint32_t system_millis = 0;

void timers_init(void) {
    
    // Timer1: 1 kHz Control Loop
    // PR1 = (Fcy / Freq) - 1 = (70e6 / 1000) - 1 = 69999
   
    T1CON = 0x0000;      // Stop timer, clear config
    TMR1 = 0;            // Clear counter
    PR1 = 8749;         // Period for 1 kHz @ 70 MHz, 1:1 prescaler
    T1CONbits.TCKPS = 0; // Prescaler 1:1
    T1CONbits.TCS = 0;   // Internal clock (Fcy)
    
    // Configure interrupt: Priority 5, enable
    IPC0bits.T1IP = 5;
    IFS0bits.T1IF = 0;   // Clear flag
    IEC0bits.T1IE = 1;   // Enable interrupt
    
    T1CONbits.TON = 1;   // Start Timer1

    
    // Timer3: 10 Hz Sampling (Magnetometer, Distance)
    // PR3 = (Fcy / (Freq * Prescaler)) - 1
    // With 1:256 prescaler: PR3 = (70e6 / (10 * 256)) - 1 = 27343
    
    T3CON = 0x0000;
    TMR3 = 0;
    PR3 = 27343U;         // Period for 10 Hz @ 70 MHz, 1:256 prescaler
    T3CONbits.TCKPS = 3; // Prescaler 1:256
    T3CONbits.TCS = 0;   // Internal clock
    
    // Configure interrupt: Priority 4 (slightly lower than control loop)
    IPC2bits.T3IP = 4;
    IFS0bits.T3IF = 0;
    IEC0bits.T3IE = 1;
    
    T3CONbits.TON = 1;   // Start Timer3
}


// 1 kHz ISR: Main control loop heartbeat

void __attribute__((interrupt, no_auto_psv)) _T1Interrupt(void) {
    IFS0bits.T1IF = 0;   // Clear interrupt flag
    
    system_millis++;     // Update millisecond counter
    timer_1kHz_flag = true; // Signal main loop
}


// 10 Hz ISR: Sensor sampling & logging derivation

void __attribute__((interrupt, no_auto_psv)) _T3Interrupt(void) {
    IFS0bits.T3IF = 0;   // Clear interrupt flag
    
    timer_10Hz_flag = true; // Signal magnetometer/distance sampling
    
    // Derive 1 Hz flag from 10 Hz ticks
    tick_10Hz_count++;
    if (tick_10Hz_count >= 10) {
        tick_10Hz_count = 0;
        timer_1Hz_flag = true; // Signal battery/state logging
    }
}


// Utility: Return system uptime in milliseconds

uint32_t millis(void) {
    uint32_t ms;
    // Critical section: disable interrupts briefly to read 32-bit value atomically
    __builtin_disi(0x3F);
    ms = system_millis;
    __builtin_disi(0);
    return ms;
}


// Utility: Busy-wait delay (use only in init, not in main loop!)

void delay_ms(uint16_t ms) {
    uint32_t start = millis();
    while ((millis() - start) < ms);
}
