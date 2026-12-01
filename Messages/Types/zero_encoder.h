#ifndef MOTOR_PROTOCOL_ZERO_ENCODER_H
#define MOTOR_PROTOCOL_ZERO_ENCODER_H

#include "../message_support.h"

/* The selection bitmap requests a position zero on the selected encoders. */
enum {
    MOTOR_MSG_ZERO_ENCODER = 0x23,
    MOTOR_ZERO_ENCODER_LENGTH = MOTOR_AXIS_MASK_LENGTH
};

#define MOTOR_ZERO_ENCODER_SPEC \
    { .layout = MOTOR_PAYLOAD_AXES_EMPTY, .length = MOTOR_ZERO_ENCODER_LENGTH }

#endif
