#ifndef MOTOR_PROTOCOL_SET_SPEED_H
#define MOTOR_PROTOCOL_SET_SPEED_H

#include "../message_support.h"

/* A selection bitmap precedes six fixed records. Each carries signed RPM (i8) and duration (u32 milliseconds). */
enum {
    MOTOR_MSG_SET_SPEED = 0x12,
    MOTOR_SET_SPEED_LENGTH = MOTOR_AXIS_MASK_LENGTH + MOTOR_PROTOCOL_AXES * 5
};

#define MOTOR_SET_SPEED_SPEC \
    { .layout = MOTOR_PAYLOAD_AXES_TIMED_I8, .length = MOTOR_SET_SPEED_LENGTH }

#endif
