#ifndef MOTOR_PROTOCOL_SET_ENCODER_SIGN_H
#define MOTOR_PROTOCOL_SET_ENCODER_SIGN_H

#include "message_support.h"

/* Motor ID (u8), followed by encoder sign (i8). */
enum {
    MOTOR_MSG_SET_ENCODER_SIGN = 0x09,
    MOTOR_SET_ENCODER_SIGN_LENGTH = 2
};

#define MOTOR_SET_ENCODER_SIGN_SPEC \
    { .layout = MOTOR_PAYLOAD_MOTOR_I8, .length = MOTOR_SET_ENCODER_SIGN_LENGTH }

#endif
