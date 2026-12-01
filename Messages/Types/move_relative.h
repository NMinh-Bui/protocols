#ifndef MOTOR_PROTOCOL_MOVE_RELATIVE_H
#define MOTOR_PROTOCOL_MOVE_RELATIVE_H

#include "../message_support.h"

/* A selection bitmap precedes six fixed records. Each carries signed degrees (i16) and maximum RPM times 100 (u16). */
enum {
    MOTOR_MSG_MOVE_RELATIVE = 0x13,
    MOTOR_MOVE_RELATIVE_LENGTH = MOTOR_AXIS_MASK_LENGTH + MOTOR_PROTOCOL_AXES * 4
};

#define MOTOR_MOVE_RELATIVE_SPEC \
    { .layout = MOTOR_PAYLOAD_AXES_ANGLE_LIMIT, .length = MOTOR_MOVE_RELATIVE_LENGTH }

#endif
