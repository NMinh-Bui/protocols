#ifndef MOTOR_PROTOCOL_ACK_H
#define MOTOR_PROTOCOL_ACK_H

#include "../message_support.h"

/* Acknowledges the command identified by its request sequence and ID. */
enum {
    MOTOR_MSG_ACK = 0xE0,
    MOTOR_ACK_LENGTH = 6,
    MOTOR_ACK_SYSTEM_FLAGS_OFFSET = MOTOR_ACK_LENGTH + MOTOR_PROTOCOL_AXES,
    MOTOR_BATCH_ACK_LENGTH = MOTOR_ACK_SYSTEM_FLAGS_OFFSET + 2
};

typedef struct {
    uint32_t request_sequence;
    uint8_t request_id;
    MotorResult result;
    bool has_axis_results;
    MotorResult axis_results[MOTOR_PROTOCOL_AXES];
    uint16_t system_error_flags;
} MotorAck;

/* Write the request identity and result into an ACK payload. */
static inline void MotorMessage_EncodeAck(const MotorAck *ack, uint32_t sequence, ProtocolFrame *frame) {
    uint8_t length = ack->has_axis_results ? MOTOR_BATCH_ACK_LENGTH : MOTOR_ACK_LENGTH;
    MotorMessage_SetHeader(frame, sequence, MOTOR_MSG_ACK, length);
    Wire_Write(frame->payload, 4, ack->request_sequence);
    frame->payload[4] = ack->request_id;
    frame->payload[5] = (uint8_t)ack->result;
    if (ack->has_axis_results) {
        for (unsigned i = 0; i < MOTOR_PROTOCOL_AXES; ++i) {
            frame->payload[MOTOR_ACK_LENGTH + i] = (uint8_t)ack->axis_results[i];
        }
        Wire_Write(&frame->payload[MOTOR_ACK_SYSTEM_FLAGS_OFFSET], 2, ack->system_error_flags);
    }
}

/* Read the identity and result of an acknowledged request. */
static inline bool MotorMessage_DecodeAck(const ProtocolFrame *frame, MotorAck *ack) {
    if (frame->id != MOTOR_MSG_ACK ||
        (frame->length != MOTOR_ACK_LENGTH && frame->length != MOTOR_BATCH_ACK_LENGTH)) {
        return false;
    }
    *ack = (MotorAck){
        .request_sequence = (uint32_t)Wire_ReadUnsigned(frame->payload, 4),
        .request_id = frame->payload[4],
        .result = (MotorResult)frame->payload[5],
        .has_axis_results = frame->length == MOTOR_BATCH_ACK_LENGTH
    };
    if (ack->has_axis_results) {
        for (unsigned i = 0; i < MOTOR_PROTOCOL_AXES; ++i) {
            ack->axis_results[i] = (MotorResult)frame->payload[MOTOR_ACK_LENGTH + i];
        }
        ack->system_error_flags = (uint16_t)Wire_ReadUnsigned(&frame->payload[MOTOR_ACK_SYSTEM_FLAGS_OFFSET], 2);
    }
    return true;
}

#endif
