/* 
 * File:   i2c.h
 * Author: Sarvenaz
 *
 * Created on April 16, 2026, 12:47 PM
 */

#ifndef I2C_H
#define I2C_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

void i2c1_init(uint32_t baud_rate);
bool i2c1_start(void);
bool i2c1_restart(void);
void i2c1_stop(void);
bool i2c1_send_byte(uint8_t data);
uint8_t i2c1_read_byte(bool send_ack);
void i2c1_wait_idle(void);

#endif // I2C_H