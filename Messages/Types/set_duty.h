#ifndef MOTOR_PROTOCOL_SET_DUTY_H
#define MOTOR_PROTOCOL_SET_DUTY_H

#include "../message_support.h"

/* A selection bitmap precedes six fixed records. Each carries signed duty percent (i8) and duration (u32 milliseconds). */
enum {
    MOTOR_MSG_SET_DUTY = 0x11,
    MOTOR_SET_DUTY_LENGTH = MOTOR_AXIS_MASK_LENGTH + MOTOR_PROTOCOL_AXES * 5
};

#define MOTOR_SET_DUTY_SPEC \
    { .layout = MOTOR_PAYLOAD_AXES_TIMED_I8, .length = MOTOR_SET_DUTY_LENGTH }

#endif
