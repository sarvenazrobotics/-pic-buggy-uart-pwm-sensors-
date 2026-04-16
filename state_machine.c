/*
 * File:   state_machine.c
 * Author: Sarvenaz
 *
 * Created on April 16, 2026, 11:52 AM
 */


#include "state_machine.h"
#include "uart.h"
#include "pwm.h"
#include "adc.h"
#include "magnetometer.h"
#include <stdio.h>
#include <string.h>

volatile SystemState system_state = STATE_WAIT_START;

// Private state tracking
static Command current_cmd = {0, 0};
static uint32_t cmd_remaining_ms = 0;
static uint32_t obstacle_clear_ms = 0;
static uint16_t led_blink_counter = 0;
static bool re8_prev = true, re9_prev = true; // Assumes active-low buttons with pull-ups

// Default movement speed (0-100 % duty cycle)
#define DEFAULT_PWM_SPEED 50

void state_machine_init(void) {
    system_state = STATE_WAIT_START;
    pwm_set_motors(0, 0);
    ir_sensor_enable(true); // Enable IR sensor on RB9/RA3
}

// Simple edge detection for buttons
static bool button_re8_pressed(void) {
    bool curr = (PORTEbits.RE8 == 0);
    bool edge = curr && !re8_prev;
    re8_prev = curr;
    return edge;
}

static bool button_re9_pressed(void) {
    bool curr = (PORTEbits.RE9 == 0);
    bool edge = curr && !re9_prev;
    re9_prev = curr;
    return edge;
}

static void set_led(bool on) {
    LATAbits.LATA0 = on ? 1 : 0;
}

static const char* state_to_string(SystemState s) {
    switch(s) {
        case STATE_WAIT_START:    return "WAIT_FOR_START";
        case STATE_EXECUTE:       return "EXECUTE";
        case STATE_WAITING_CMD:   return "WAITING_COMMANDS";
        case STATE_OBSTACLE_CLOSE:return "OBSTACLE_TOO_CLOSE";
        default:                  return "UNKNOWN";
    }
}

// ??????????????????????????????????????????????????????????????
// 1 kHz Control Loop
// ??????????????????????????????????????????????????????????????
void state_machine_1kHz_task(void) {
    // 1. Read IR Distance
    uint16_t raw_ir = adc_read_ir_raw();
    uint16_t dist_cm = adc_raw_to_distance_cm(raw_ir);
    bool obstacle_detected = (dist_cm < 20);

    // 2. LED Blink @ 1 Hz (500ms ON, 500ms OFF)
    led_blink_counter++;
    if (led_blink_counter >= 1000) {
        led_blink_counter = 0;
        static bool led_state = false;
        led_state = !led_state;
        // Spec requires blink in WAIT_FOR_START and EXECUTE. Blinking in all states is safe.
        set_led(led_state);
    }

    // 3. Button Handling
    if (button_re8_pressed()) {
        if (system_state == STATE_WAIT_START) {
            system_state = STATE_EXECUTE;
        } else {
            // RE8 pressed again -> Reset to WAIT_START
            system_state = STATE_WAIT_START;
            commands_clear();
            pwm_set_motors(0, 0);
            cmd_remaining_ms = 0;
        }
    }

    if (button_re9_pressed() && system_state == STATE_EXECUTE) {
        // Skip current command immediately
        cmd_remaining_ms = 0;
        pwm_set_motors(0, 0);
    }

    // 4. State Machine Logic
    switch (system_state) {
        case STATE_WAIT_START:
            pwm_set_motors(0, 0);
            break;

        case STATE_EXECUTE:
            if (cmd_remaining_ms == 0) {
                // Load next command from FIFO
                if (commands_pop(&current_cmd)) {
                    cmd_remaining_ms = current_cmd.duration_ms;
                    int16_t l_pwm = 0, r_pwm = 0;
                    switch(current_cmd.type) {
                        case CMD_FORWARD:  l_pwm = DEFAULT_PWM_SPEED; r_pwm = DEFAULT_PWM_SPEED; break;
                        case CMD_CCW:      l_pwm = -DEFAULT_PWM_SPEED; r_pwm = DEFAULT_PWM_SPEED; break;
                        case CMD_CW:       l_pwm = DEFAULT_PWM_SPEED; r_pwm = -DEFAULT_PWM_SPEED; break;
                        case CMD_BACKWARD: l_pwm = -DEFAULT_PWM_SPEED; r_pwm = -DEFAULT_PWM_SPEED; break;
                    }
                    pwm_set_motors(l_pwm, r_pwm);
                } else {
                    // FIFO empty -> transition to waiting
                    system_state = STATE_WAITING_CMD;
                    pwm_set_motors(0, 0);
                }
            } else {
                cmd_remaining_ms--; // Decrement command timer
            }
            break;

        case STATE_WAITING_CMD:
            pwm_set_motors(0, 0);
            if (!commands_is_empty()) {
                system_state = STATE_EXECUTE;
            }
            break;

        case STATE_OBSTACLE_CLOSE:
            // Safety: stop motors while obstacle is close
            pwm_set_motors(0, 0);
            if (!obstacle_detected) {
                obstacle_clear_ms++;
                if (obstacle_clear_ms >= 1000) { // 1 second clear
                    obstacle_clear_ms = 0;
                    system_state = STATE_EXECUTE;
                    // Resume: cmd_remaining_ms is preserved, so it continues where it left off
                }
            } else {
                obstacle_clear_ms = 0; // Reset clear timer if obstacle reappears
            }
            break;
    }

    // 5. Obstacle Detection Trigger
    if (system_state == STATE_EXECUTE && obstacle_detected) {
        system_state = STATE_OBSTACLE_CLOSE;
        obstacle_clear_ms = 0;
    }
}

// ?????????????????????????????????????????????????????????????
// 10 Hz Logging: Distance & Magnetometer
// ??????????????????????????????????????????????????????????????
void state_machine_10Hz_task(void) {
    char buf[32];
    
    // Distance
    uint16_t dist_cm = adc_raw_to_distance_cm(adc_read_ir_raw());
    sprintf(buf, "$MDIST,%u*\r\n", dist_cm);
    uart_put_string(buf);

    // Magnetometer
    MagData mag;
    if (mag_read(&mag)) {
        sprintf(buf, "$MMAG,%d,%d,%d*\r\n", mag.x, mag.y, mag.z);
        uart_put_string(buf);
    }
}

// ??????????????????????????????????????????????????????????????
// 1 Hz Logging: Battery & State
// ??????????????????????????????????????????????????????????????
void state_machine_1Hz_task(void) {
    char buf[32];
    
    // Battery
    float v_batt = adc_raw_to_battery_volts(adc_read_battery_raw());
    sprintf(buf, "$MBATT,%.2f*\r\n", (double)v_batt);
    uart_put_string(buf);

    // State
    sprintf(buf, "$MSTAT,%s*\r\n", state_to_string(system_state));
    uart_put_string(buf);
}
