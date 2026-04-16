/* 
 * File:   timer.h
 * Author: Sarve
 *
 * Created on April 16, 2026, 1:04 PM
 */

#ifndef TIMERS_H
#define TIMERS_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

// Volatile flags for main loop polling (thread-safe)
extern volatile bool timer_1kHz_flag;
extern volatile bool timer_10Hz_flag;
extern volatile bool timer_1Hz_flag;

// Initialization
void timers_init(void);

// Timing utilities
uint32_t millis(void);        // Returns uptime in ms (wraps after ~49 days)
void delay_ms(uint16_t ms);   // Busy-wait delay (use sparingly)

// Interrupt Service Routines
void __attribute__((interrupt, no_auto_psv)) _T1Interrupt(void);
void __attribute__((interrupt, no_auto_psv)) _T3Interrupt(void);

#endif // TIMERS_H