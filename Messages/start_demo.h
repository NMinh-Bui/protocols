#ifndef MOTOR_PROTOCOL_START_DEMO_H
#define MOTOR_PROTOCOL_START_DEMO_H

#include "message_support.h"

/* An empty payload requests the configured demo sequence. */
enum {
    MOTOR_MSG_START_DEMO = 0x0B,
    MOTOR_START_DEMO_LENGTH = 0
};

#define MOTOR_START_DEMO_SPEC \
    { .layout = MOTOR_PAYLOAD_EMPTY, .length = MOTOR_START_DEMO_LENGTH }

#endif
