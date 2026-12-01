#ifndef MOTOR_PROTOCOL_SET_ENCODER_COUNTS_H
#define MOTOR_PROTOCOL_SET_ENCODER_COUNTS_H

#include "../message_support.h"

/* A selection bitmap precedes six fixed records. Each carries output counts per revolution (u16). */
enum {
    MOTOR_MSG_SET_ENCODER_COUNTS = 0x21,
    MOTOR_SET_ENCODER_COUNTS_LENGTH = MOTOR_AXIS_MASK_LENGTH + MOTOR_PROTOCOL_AXES * 2
};

#define MOTOR_SET_ENCODER_COUNTS_SPEC \
    { .layout = MOTOR_PAYLOAD_AXES_U16, .length = MOTOR_SET_ENCODER_COUNTS_LENGTH }

#endif
