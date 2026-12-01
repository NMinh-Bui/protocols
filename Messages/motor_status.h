#ifndef MOTOR_PROTOCOL_STATUS_H
#define MOTOR_PROTOCOL_STATUS_H

#include "message_support.h"

/* Reports the status snapshot for one motor. */
enum {
    MOTOR_MSG_STATUS = 0x81,
    MOTOR_STATUS_LENGTH = 33
};

typedef struct {
    uint32_t request_sequence;
    uint8_t motor;
    MotorMode mode;
    uint8_t duty_percent;
    int8_t direction;
    int32_t rpm_x100;
    int64_t position;
    int64_t target;
    uint16_t counts_per_rev;
    uint8_t flags;
    MotorFault fault;
    uint8_t fault_motor;
} MotorStatus;

/* Write the status fields at their fixed wire offsets. */
static inline void MotorMessage_EncodeStatus(const MotorStatus *status, uint32_t sequence, ProtocolFrame *frame) {
    MotorMessage_SetHeader(frame, sequence, MOTOR_MSG_STATUS, MOTOR_STATUS_LENGTH);
    uint8_t *p = frame->payload;
    Wire_Write(&p[0], 4, status->request_sequence);
    p[4] = status->motor;
    p[5] = (uint8_t)status->mode;
    p[6] = status->duty_percent;
    p[7] = (uint8_t)status->direction;
    Wire_Write(&p[8], 4, (uint32_t)status->rpm_x100);
    Wire_Write(&p[12], 8, (uint64_t)status->position);
    Wire_Write(&p[20], 8, (uint64_t)status->target);
    Wire_Write(&p[28], 2, status->counts_per_rev);
    p[30] = status->flags;
    p[31] = (uint8_t)status->fault;
    p[32] = status->fault_motor;
}

/* Restore a motor snapshot from its fixed wire layout. */
static inline bool MotorMessage_DecodeStatus(const ProtocolFrame *frame, MotorStatus *status) {
    if (!MotorMessage_Matches(frame, MOTOR_MSG_STATUS, MOTOR_STATUS_LENGTH)) {
        return false;
    }
    const uint8_t *p = frame->payload;
    *status = (MotorStatus){
        .request_sequence = (uint32_t)Wire_ReadUnsigned(&p[0], 4),
        .motor = p[4],
        .mode = (MotorMode)p[5],
        .duty_percent = p[6],
        .direction = (int8_t)Wire_ReadSigned(&p[7], 1),
        .rpm_x100 = (int32_t)Wire_ReadSigned(&p[8], 4),
        .position = Wire_ReadSigned(&p[12], 8),
        .target = Wire_ReadSigned(&p[20], 8),
        .counts_per_rev = (uint16_t)Wire_ReadUnsigned(&p[28], 2),
        .flags = p[30],
        .fault = (MotorFault)p[31],
        .fault_motor = p[32]
    };
    return true;
}

#endif
