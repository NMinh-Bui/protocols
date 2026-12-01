#ifndef MOTOR_PROTOCOL_MOVE_RELATIVE_H
#define MOTOR_PROTOCOL_MOVE_RELATIVE_H

#include "message_support.h"

/* Motor ID (u8), followed by signed output-shaft degrees (i16). */
enum {
    MOTOR_MSG_MOVE_RELATIVE = 0x02,
    MOTOR_MOVE_RELATIVE_LENGTH = 3
};

#define MOTOR_MOVE_RELATIVE_SPEC \
    { .layout = MOTOR_PAYLOAD_MOTOR_I16, .length = MOTOR_MOVE_RELATIVE_LENGTH }

#endif
