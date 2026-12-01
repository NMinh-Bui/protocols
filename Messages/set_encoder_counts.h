#ifndef MOTOR_PROTOCOL_SET_ENCODER_COUNTS_H
#define MOTOR_PROTOCOL_SET_ENCODER_COUNTS_H

#include "message_support.h"

/* Motor ID (u8), followed by output counts per revolution (u16). */
enum {
    MOTOR_MSG_SET_ENCODER_COUNTS = 0x08,
    MOTOR_SET_ENCODER_COUNTS_LENGTH = 3
};

#define MOTOR_SET_ENCODER_COUNTS_SPEC \
    { .layout = MOTOR_PAYLOAD_MOTOR_U16, .length = MOTOR_SET_ENCODER_COUNTS_LENGTH }

#endif
