/* 
 * File:   state_machine.h
 * Author: Sarve
 *
 * Created on April 16, 2026, 11:48 AM
 */

#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>
#include "commands.h"

typedef enum {
    STATE_WAIT_START,
    STATE_EXECUTE,
    STATE_WAITING_CMD,
    STATE_OBSTACLE_CLOSE
} SystemState;

extern volatile SystemState system_state;

void state_machine_init(void);
void state_machine_1kHz_task(void);  // Control loop, IR, buttons, state logic
void state_machine_10Hz_task(void);  // Distance & Magnetometer logging
void state_machine_1Hz_task(void);   // Battery & State logging

#endif // STATE_MACHINE_H
