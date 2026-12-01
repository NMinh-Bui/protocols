#ifndef MOTOR_PROTOCOL_KEEPALIVE_H
#define MOTOR_PROTOCOL_KEEPALIVE_H

#include "message_support.h"

/* Motor ID (u8), with zero selecting all motors. */
enum {
    MOTOR_MSG_KEEPALIVE = 0x04,
    MOTOR_KEEPALIVE_LENGTH = 1
};

#define MOTOR_KEEPALIVE_SPEC \
    { .layout = MOTOR_PAYLOAD_MOTOR, .length = MOTOR_KEEPALIVE_LENGTH }

#endif
