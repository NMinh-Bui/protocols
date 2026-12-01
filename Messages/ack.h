#ifndef MOTOR_PROTOCOL_ACK_H
#define MOTOR_PROTOCOL_ACK_H

#include "message_support.h"

/* Acknowledges the command identified by its request sequence and ID. */
enum {
    MOTOR_MSG_ACK = 0x80,
    MOTOR_ACK_LENGTH = 6
};

typedef struct {
    uint32_t request_sequence;
    uint8_t request_id;
    MotorResult result;
} MotorAck;

/* Write the request identity and result into an ACK payload. */
static inline void MotorMessage_EncodeAck(const MotorAck *ack, uint32_t sequence, ProtocolFrame *frame) {
    MotorMessage_SetHeader(frame, sequence, MOTOR_MSG_ACK, MOTOR_ACK_LENGTH);
    Wire_Write(frame->payload, 4, ack->request_sequence);
    frame->payload[4] = ack->request_id;
    frame->payload[5] = (uint8_t)ack->result;
}

/* Read the identity and result of an acknowledged request. */
static inline bool MotorMessage_DecodeAck(const ProtocolFrame *frame, MotorAck *ack) {
    if (!MotorMessage_Matches(frame, MOTOR_MSG_ACK, MOTOR_ACK_LENGTH)) {
        return false;
    }
    *ack = (MotorAck){
        .request_sequence = (uint32_t)Wire_ReadUnsigned(frame->payload, 4),
        .request_id = frame->payload[4],
        .result = (MotorResult)frame->payload[5]
    };
    return true;
}

#endif
