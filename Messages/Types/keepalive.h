#ifndef MOTOR_PROTOCOL_KEEPALIVE_H
#define MOTOR_PROTOCOL_KEEPALIVE_H

#include "../message_support.h"

/* Empty link check for the controller. */
enum {
    MOTOR_MSG_KEEPALIVE = 0x01,
    MOTOR_KEEPALIVE_LENGTH = 0
};

#define MOTOR_KEEPALIVE_SPEC \
    { .layout = MOTOR_PAYLOAD_EMPTY, .length = MOTOR_KEEPALIVE_LENGTH }

#endif
