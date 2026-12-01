#ifndef MOTOR_PROTOCOL_GET_STATUS_H
#define MOTOR_PROTOCOL_GET_STATUS_H

#include "message_support.h"

/* Motor ID (u8), with zero requesting all motor snapshots. */
enum {
    MOTOR_MSG_GET_STATUS = 0x05,
    MOTOR_GET_STATUS_LENGTH = 1
};

#define MOTOR_GET_STATUS_SPEC \
    { .layout = MOTOR_PAYLOAD_MOTOR, .length = MOTOR_GET_STATUS_LENGTH }

#endif
