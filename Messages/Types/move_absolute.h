#ifndef MOTOR_PROTOCOL_MOVE_ABSOLUTE_H
#define MOTOR_PROTOCOL_MOVE_ABSOLUTE_H

#include "../message_support.h"

/* A selection bitmap precedes six signed targets (i16 degrees) and RPM limits (u16 RPM times 100). */
enum {
    MOTOR_MSG_MOVE_ABSOLUTE = 0x14,
    MOTOR_MOVE_ABSOLUTE_LENGTH = MOTOR_AXIS_MASK_LENGTH + MOTOR_PROTOCOL_AXES * 4
};

#define MOTOR_MOVE_ABSOLUTE_SPEC \
    { .layout = MOTOR_PAYLOAD_AXES_ANGLE_LIMIT, .length = MOTOR_MOVE_ABSOLUTE_LENGTH }

#endif
