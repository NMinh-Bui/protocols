#ifndef MOTOR_PROTOCOL_START_DEMO_H
#define MOTOR_PROTOCOL_START_DEMO_H

#include "../message_support.h"

/* An optional scenario ID selects which demo sequence to start. */
enum {
    MOTOR_MSG_START_DEMO = 0x03,
    MOTOR_DEMO_DEFAULT_SCENARIO = 0,
    MOTOR_START_DEMO_LENGTH = 0,
    MOTOR_START_DEMO_SCENARIO_LENGTH = 1
};

#define MOTOR_START_DEMO_SPEC \
    { .layout = MOTOR_PAYLOAD_OPTIONAL_U8, .length = MOTOR_START_DEMO_SCENARIO_LENGTH }

#endif
