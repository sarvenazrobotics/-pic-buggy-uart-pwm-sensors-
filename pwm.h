/* 
 * File:   pwm.h
 * Author: Sarvenaz
 *
 * Created on April 16, 2026, 11:47 AM
 */

#ifndef PWM_H
#define PWM_H

#include <xc.h>
#include <stdint.h>

/**
 * @brief Initialize PWM modules (OC1-OC4) and Timer 2.
 *        Sets up 10 kHz PWM on RD1-RD4.
 */
void pwm_init(void);

/**
 * @brief Set motor speeds.
 * @param left_pwm  -100 (full reverse) to +100 (full forward). 0 stops motor.
 * @param right_pwm -100 (full reverse) to +100 (full forward). 0 stops motor.
 */
void pwm_set_motors(int16_t left_pwm, int16_t right_pwm);

#endif // PWM_H

