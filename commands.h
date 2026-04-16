/* 
 * File:   commands.h
 * Author: Sarvenaz
 *
 * Created on April 16, 2026, 11:48 AM
 */

#ifndef COMMANDS_H
#define COMMANDS_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

// Command types based on spec
typedef enum {
    CMD_FORWARD   = 1,
    CMD_CCW       = 2,
    CMD_CW        = 3,
    CMD_BACKWARD  = 4
} CommandType;

typedef struct {
    CommandType type;
    uint16_t duration_ms; // Duration in milliseconds
} Command;

#define COMMAND_FIFO_SIZE 10

// Public API
void commands_init(void);
bool commands_is_full(void);
bool commands_is_empty(void);
uint8_t commands_count(void);
bool commands_push(Command cmd);
bool commands_pop(Command* cmd);
bool commands_peek(Command* cmd);
void commands_clear(void);

// Parser function: Feed characters from UART RX here
// Returns true if a valid command was fully parsed and processed
bool commands_parse_char(uint8_t ch);

#endif // COMMANDS_H

