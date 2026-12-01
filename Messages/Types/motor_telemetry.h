#ifndef MOTOR_PROTOCOL_TELEMETRY_H
#define MOTOR_PROTOCOL_TELEMETRY_H

#include "../message_support.h"

enum {
    MOTOR_MSG_TELEMETRY = 0x84,
    MOTOR_TELEMETRY_AXES = MOTOR_PROTOCOL_AXES,
    MOTOR_TELEMETRY_HEADER_SIZE = 3,
    MOTOR_TELEMETRY_RECORD_SIZE = 23,
    MOTOR_TELEMETRY_LENGTH = MOTOR_TELEMETRY_HEADER_SIZE + MOTOR_TELEMETRY_AXES * MOTOR_TELEMETRY_RECORD_SIZE
};

typedef struct {
    int64_t position_deg_x100;
    int32_t rpm_x100;
    uint8_t duty_percent;
    uint8_t calibration;
    uint8_t mode;
    int64_t target_deg_x100;
} MotorTelemetryAxis;

typedef struct {
    MotorTelemetryAxis axes[MOTOR_TELEMETRY_AXES];
    uint8_t flags;
    MotorFault fault;
    uint8_t fault_motor;
} MotorTelemetry;

/* Encode six motor snapshots and their shared fault in one frame. */
static inline void MotorMessage_EncodeTelemetry(const MotorTelemetry *status, uint32_t sequence,
                                                 ProtocolFrame *frame) {
    MotorMessage_SetHeader(frame, sequence, MOTOR_MSG_TELEMETRY, MOTOR_TELEMETRY_LENGTH);
    frame->payload[0] = status->flags;
    frame->payload[1] = (uint8_t)status->fault;
    frame->payload[2] = status->fault_motor;
    for (unsigned i = 0; i < MOTOR_TELEMETRY_AXES; ++i) {
        const MotorTelemetryAxis *axis = &status->axes[i];
        uint8_t *p = &frame->payload[MOTOR_TELEMETRY_HEADER_SIZE + i * MOTOR_TELEMETRY_RECORD_SIZE];
        Wire_Write(&p[0], 8, (uint64_t)axis->position_deg_x100);
        Wire_Write(&p[8], 4, (uint32_t)axis->rpm_x100);
        p[12] = axis->duty_percent;
        p[13] = axis->calibration;
        p[14] = axis->mode;
        Wire_Write(&p[15], 8, (uint64_t)axis->target_deg_x100);
    }
}

/* Decode the shared fault and the six records in M1 through M6 order. */
static inline bool MotorMessage_DecodeTelemetry(const ProtocolFrame *frame, MotorTelemetry *status) {
    if (!MotorMessage_Matches(frame, MOTOR_MSG_TELEMETRY, MOTOR_TELEMETRY_LENGTH)) {
        return false;
    }
    status->flags = frame->payload[0];
    status->fault = (MotorFault)frame->payload[1];
    status->fault_motor = frame->payload[2];
    for (unsigned i = 0; i < MOTOR_TELEMETRY_AXES; ++i) {
        const uint8_t *p = &frame->payload[MOTOR_TELEMETRY_HEADER_SIZE + i * MOTOR_TELEMETRY_RECORD_SIZE];
        status->axes[i] = (MotorTelemetryAxis){
            .position_deg_x100 = Wire_ReadSigned(&p[0], 8),
            .rpm_x100 = (int32_t)Wire_ReadSigned(&p[8], 4),
            .duty_percent = p[12],
            .calibration = p[13],
            .mode = p[14],
            .target_deg_x100 = Wire_ReadSigned(&p[15], 8)
        };
    }
    return true;
}

#endif
