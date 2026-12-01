#ifndef MOTOR_PROTOCOL_SET_ENCODER_SIGN_H
#define MOTOR_PROTOCOL_SET_ENCODER_SIGN_H

#include "../message_support.h"

/* A selection bitmap precedes six fixed records. Each carries encoder sign (i8). */
enum {
    MOTOR_MSG_SET_ENCODER_SIGN = 0x22,
    MOTOR_SET_ENCODER_SIGN_LENGTH = MOTOR_AXIS_MASK_LENGTH + MOTOR_PROTOCOL_AXES * 1
};

#define MOTOR_SET_ENCODER_SIGN_SPEC \
    { .layout = MOTOR_PAYLOAD_AXES_I8, .length = MOTOR_SET_ENCODER_SIGN_LENGTH }

#endif
