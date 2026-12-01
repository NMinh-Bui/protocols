#ifndef MOTOR_PROTOCOL_SET_SPEED_H
#define MOTOR_PROTOCOL_SET_SPEED_H

#include "message_support.h"

/* Motor ID (u8), followed by signed RPM (i8). */
enum {
    MOTOR_MSG_SET_SPEED = 0x07,
    MOTOR_SET_SPEED_LENGTH = 2
};

#define MOTOR_SET_SPEED_SPEC \
    { .layout = MOTOR_PAYLOAD_MOTOR_I8, .length = MOTOR_SET_SPEED_LENGTH }

#endif
