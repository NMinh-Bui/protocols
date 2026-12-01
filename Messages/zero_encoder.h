#ifndef MOTOR_PROTOCOL_ZERO_ENCODER_H
#define MOTOR_PROTOCOL_ZERO_ENCODER_H

#include "message_support.h"

/* Motor ID (u8) for the encoder to zero. */
enum {
    MOTOR_MSG_ZERO_ENCODER = 0x0A,
    MOTOR_ZERO_ENCODER_LENGTH = 1
};

#define MOTOR_ZERO_ENCODER_SPEC \
    { .layout = MOTOR_PAYLOAD_MOTOR, .length = MOTOR_ZERO_ENCODER_LENGTH }

#endif
