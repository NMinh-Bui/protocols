#ifndef MOTOR_PROTOCOL_SET_DUTY_H
#define MOTOR_PROTOCOL_SET_DUTY_H

#include "message_support.h"

/* Motor ID (u8), followed by signed duty percent (i8). */
enum {
    MOTOR_MSG_SET_DUTY = 0x01,
    MOTOR_SET_DUTY_LENGTH = 2
};

#define MOTOR_SET_DUTY_SPEC \
    { .layout = MOTOR_PAYLOAD_MOTOR_I8, .length = MOTOR_SET_DUTY_LENGTH }

#endif
