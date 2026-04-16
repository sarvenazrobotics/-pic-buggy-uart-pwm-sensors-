/*
 * File:   i2c.c
 * Author: Sarvenaz
 *
 * Created on April 16, 2026, 12:49 PM
 */


#include "i2c.h"

void i2c1_init(uint32_t baud_rate) {
    // I2C1 pins: RG2 (SDA1), RG3 (SCL1) on dsPIC33EP512MU810
      ANSELG &= ~((1 << 2) | (1 << 3));

    // Baud Rate Generator: BRG = (FCY / (2 * FSCL)) - (FCY / 10000000)
    // FCY = 70MHz, FSCL = 400kHz -> BRG ? 80
    I2C1BRG = (70000000UL / (2UL * baud_rate)) - 7UL;
    
    I2C1CON = 0x8000; // Enable I2C, 7-bit addressing, SM disabled
    I2C1STAT = 0x0000;
}

void i2c1_wait_idle(void) {
    while(I2C1CONbits.SEN || I2C1CONbits.RSEN || I2C1CONbits.PEN ||
          I2C1CONbits.RCEN || I2C1CONbits.ACKEN || I2C1STATbits.TRSTAT);
}

bool i2c1_start(void) {
    i2c1_wait_idle();
    I2C1CONbits.SEN = 1;
    while(I2C1CONbits.SEN);
    return !I2C1STATbits.BCL; // Returns false if bus collision
}

bool i2c1_restart(void) {
    i2c1_wait_idle();
    I2C1CONbits.RSEN = 1;
    while(I2C1CONbits.RSEN);
    return !I2C1STATbits.BCL;
}

void i2c1_stop(void) {
    i2c1_wait_idle();
    I2C1CONbits.PEN = 1;
    while(I2C1CONbits.PEN);
}

bool i2c1_send_byte(uint8_t data) {
    i2c1_wait_idle();
    I2C1TRN = data;
    while(I2C1STATbits.TBF || I2C1STATbits.TRSTAT);
    return !I2C1STATbits.ACKSTAT; // ACKSTAT=0 means slave ACKed
}

uint8_t i2c1_read_byte(bool send_ack) {
    i2c1_wait_idle();
    I2C1CONbits.RCEN = 1;
    while(I2C1CONbits.RCEN);
    
    I2C1CONbits.ACKDT = send_ack ? 0 : 1; // 0=ACK, 1=NACK
    I2C1CONbits.ACKEN = 1;
    while(I2C1CONbits.ACKEN);
    
    return I2C1RCV;
}
