/* 
 * File:   uart.h
 * Author: Sarvenaz
 *
 * Created on April 16, 2026, 11:48 AM
 */

#ifndef UART_H
#define UART_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

#define UART_BAUD_RATE      115200
#define UART_RX_BUFFER_SIZE 512  // Power of 2 for efficient masking
#define UART_TX_BUFFER_SIZE 512

// Circular buffer structures
typedef struct {
    uint8_t buffer[UART_RX_BUFFER_SIZE];
    volatile uint16_t head;
    volatile uint16_t tail;
} RxBuffer;

typedef struct {
    uint8_t buffer[UART_TX_BUFFER_SIZE];
    volatile uint16_t head;
    volatile uint16_t tail;
} TxBuffer;

extern RxBuffer uart_rx_buf;
extern TxBuffer uart_tx_buf;

// Initialization
void uart_init(void);

// TX Functions (Thread-safe)
bool uart_put_char(uint8_t ch);
bool uart_put_string(const char* str);
void uart_flush_tx(void);

// RX Functions (Thread-safe)
uint8_t uart_get_char(void);
bool uart_rx_empty(void);

// Interrupt Service Routines (called by hardware)
void __attribute__((interrupt, no_auto_psv)) _U1RXInterrupt(void);
void __attribute__((interrupt, no_auto_psv)) _U1TXInterrupt(void);

#endif // UART_H