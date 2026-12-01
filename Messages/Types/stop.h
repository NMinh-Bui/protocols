#ifndef MOTOR_PROTOCOL_STOP_H
#define MOTOR_PROTOCOL_STOP_H

#include "../message_support.h"

/* ASCII S (0x53) requests a stop on all motors. */
enum {
    MOTOR_MSG_STOP = 0x04,
    MOTOR_STOP_LENGTH = 1,
    MOTOR_STOP_TOKEN = 0x53
};

#define MOTOR_STOP_SPEC \
    { .layout = MOTOR_PAYLOAD_FIXED_BYTE, .length = MOTOR_STOP_LENGTH, .fixed_byte = MOTOR_STOP_TOKEN }

#endif
