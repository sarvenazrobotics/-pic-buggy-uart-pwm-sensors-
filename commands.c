/*
 * File:   commands.c
 * Author: Sarvenaz
 *
 * Created on April 16, 2026, 11:51 AM
 */


#include "commands.h"
#include "uart.h"

static Command fifo[COMMAND_FIFO_SIZE];
static uint8_t head_idx = 0;
static uint8_t tail_idx = 0;
static uint8_t count = 0;

// Parser state machine states
typedef enum {
    STATE_IDLE,
    STATE_DOLLAR,
    STATE_P,
    STATE_C1,
    STATE_C2,
    STATE_M,
    STATE_D,
    STATE_COMMA1,
    STATE_TYPE,       // Parsing 'x'
    STATE_COMMA2,
    STATE_DURATION,   // Parsing 't'
    STATE_STAR        // Expecting '*'
} ParseState;

static ParseState p_state = STATE_IDLE;
static uint16_t p_duration = 0;
static uint8_t p_type = 0;

void commands_init(void) {
    commands_clear();
}

void commands_clear(void) {
    uint8_t i;
    for (i = 0; i < COMMAND_FIFO_SIZE; i++) {
        fifo[i].type = 0;
        fifo[i].duration_ms = 0;
    }
    head_idx = 0;
    tail_idx = 0;
    count = 0;
    p_state = STATE_IDLE;
    p_duration = 0;
    p_type = 0;
}

bool commands_is_full(void) {
    return count >= COMMAND_FIFO_SIZE;
}

bool commands_is_empty(void) {
    return count == 0;
}

uint8_t commands_count(void) {
    return count;
}

// Thread-safe push (disable interrupts to protect shared counter)
bool commands_push(Command cmd) {
    if (commands_is_full()) {
        return false;
    }
    
    // Critical section
    __builtin_disi(0x3F);
    fifo[head_idx] = cmd;
    head_idx = (head_idx + 1) % COMMAND_FIFO_SIZE;
    count++;
    __builtin_disi(0);
    
    return true;
}

// Thread-safe pop
bool commands_pop(Command* cmd) {
    if (commands_is_empty()) {
        return false;
    }
    
    // Critical section
    __builtin_disi(0x3F);
    *cmd = fifo[tail_idx];
    tail_idx = (tail_idx + 1) % COMMAND_FIFO_SIZE;
    count--;
    __builtin_disi(0);
    
    return true;
}

// Peek without removing
bool commands_peek(Command* cmd) {
    if (commands_is_empty()) return false;
    *cmd = fifo[tail_idx];
    return true;
}

// ??????????????????????????????????????????????????????????????
// Parser Logic
// ??????????????????????????????????????????????????????????????
bool commands_parse_char(uint8_t ch) {
    switch (p_state) {
        case STATE_IDLE:
            if (ch == '$') p_state = STATE_DOLLAR;
            break;
            
        case STATE_DOLLAR:
            if (ch == 'P') p_state = STATE_P;
            else p_state = STATE_IDLE; // Reset on mismatch
            break;
            
        case STATE_P:
            if (ch == 'C') p_state = STATE_C1;
            else p_state = STATE_IDLE;
            break;
            
        case STATE_C1:
            if (ch == 'C') p_state = STATE_C2;
            else p_state = STATE_IDLE;
            break;
            
        case STATE_C2:
            if (ch == 'M') p_state = STATE_M;
            else p_state = STATE_IDLE;
            break;
            
        case STATE_M:
            if (ch == 'D') p_state = STATE_D;
            else p_state = STATE_IDLE;
            break;
            
        case STATE_D:
            if (ch == ',') p_state = STATE_COMMA1;
            else p_state = STATE_IDLE;
            break;
            
        case STATE_COMMA1:
            // Parsing type 'x' (1 digit)
            if (ch >= '1' && ch <= '4') {
                p_type = ch - '0';
                p_state = STATE_TYPE;
            } else {
                p_state = STATE_IDLE;
            }
            break;
            
        case STATE_TYPE:
            if (ch == ',') {
                p_state = STATE_COMMA2;
                p_duration = 0; // Reset duration accumulator
            } else {
                p_state = STATE_IDLE;
            }
            break;
            
        case STATE_COMMA2:
            // Start parsing duration 't' (multi-digit integer)
            if (ch >= '0' && ch <= '9') {
                p_duration = (p_duration * 10) + (ch - '0');
                p_state = STATE_DURATION;
            } else {
                p_state = STATE_IDLE;
            }
            break;
            
        case STATE_DURATION:
            if (ch >= '0' && ch <= '9') {
                p_duration = (p_duration * 10) + (ch - '0');
            } else if (ch == '*') {
                // End of message reached
                p_state = STATE_IDLE;
                
                // Attempt to queue the command
                if (!commands_is_full()) {
                    Command new_cmd;
                    new_cmd.type = (CommandType)p_type;
                    new_cmd.duration_ms = p_duration;
                    commands_push(new_cmd);
                    
                    // Send ACK 1
                    uart_put_string("$MACK,1*\r\n");
                    return true;
                } else {
                    // FIFO Full -> Send ACK 0
                    uart_put_string("$MACK,0*\r\n");
                    return false;
                }
            } else {
                p_state = STATE_IDLE;
            }
            break;
            
        default:
            p_state = STATE_IDLE;
            break;
    }
    return false;
}