#ifndef MOTOR_PROTOCOL_MOTION_EVENT_H
#define MOTOR_PROTOCOL_MOTION_EVENT_H

#include "../message_support.h"

/* Reports a start or stop transition for one motor. */
enum {
    MOTOR_MSG_MOTION_EVENT = 0x82,
    MOTOR_MOTION_EVENT_LENGTH = 4
};

typedef struct {
    uint8_t motor;
    int8_t direction;
    MotorFault fault;
    uint8_t flags;
} MotorMotionEvent;

/* Encode direction, fault, and flags for a motion transition. */
static inline void MotorMessage_EncodeMotionEvent(const MotorMotionEvent *event, uint32_t sequence, ProtocolFrame *frame) {
    MotorMessage_SetHeader(frame, sequence, MOTOR_MSG_MOTION_EVENT, MOTOR_MOTION_EVENT_LENGTH);
    frame->payload[0] = event->motor;
    frame->payload[1] = (uint8_t)event->direction;
    frame->payload[2] = (uint8_t)event->fault;
    frame->payload[3] = event->flags;
}

/* Restore the values in a motion transition payload. */
static inline bool MotorMessage_DecodeMotionEvent(const ProtocolFrame *frame, MotorMotionEvent *event) {
    if (!MotorMessage_Matches(frame, MOTOR_MSG_MOTION_EVENT, MOTOR_MOTION_EVENT_LENGTH)) {
        return false;
    }
    *event = (MotorMotionEvent){
        .motor = frame->payload[0],
        .direction = (int8_t)Wire_ReadSigned(&frame->payload[1], 1),
        .fault = (MotorFault)frame->payload[2],
        .flags = frame->payload[3]
    };
    return true;
}

#endif
