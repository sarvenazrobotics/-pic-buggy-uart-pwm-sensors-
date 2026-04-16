/*
 * File:   main.c
 * Author: Sarvenaz
 *
 * Created on April 16, 2026, 11:50 AM
 */


#include <xc.h>
#include "init.h"
#include "uart.h"
#include "commands.h"
#include "pwm.h"
#include "adc.h"
#include "i2c.h"
#include "magnetometer.h"
#include "timers.h"
#include "state_machine.h"

int main(void) {
    // 1. Hardware Initialization
    system_init();
    
    // 2. Module Initialization
    commands_init();
    state_machine_init();

    // 3. Main Superloop
    while(1) {
        // 1 kHz Control Loop
        if (timer_1kHz_flag) {
            timer_1kHz_flag = false;
            state_machine_1kHz_task();
        }
        
        // 10 Hz Sensor Logging
        if (timer_10Hz_flag) {
            timer_10Hz_flag = false;
            state_machine_10Hz_task();
        }
        
        // 1 Hz System Logging
        if (timer_1Hz_flag) {
            timer_1Hz_flag = false;
            state_machine_1Hz_task();
        }

        // Asynchronously parse incoming UART commands
        while (!uart_rx_empty()) {
            commands_parse_char(uart_get_char());
        }
    }
}
