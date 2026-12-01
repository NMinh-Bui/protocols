#ifndef MOTOR_PROTOCOL_CLEAR_FAULT_H
#define MOTOR_PROTOCOL_CLEAR_FAULT_H

#include "../message_support.h"

/* An empty payload requests that latched faults be cleared. */
enum {
    MOTOR_MSG_CLEAR_FAULT = 0x02,
    MOTOR_CLEAR_FAULT_LENGTH = 0
};

#define MOTOR_CLEAR_FAULT_SPEC \
    { .layout = MOTOR_PAYLOAD_EMPTY, .length = MOTOR_CLEAR_FAULT_LENGTH }

#endif
