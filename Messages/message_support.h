#ifndef MOTOR_PROTOCOL_MESSAGE_SUPPORT_H
#define MOTOR_PROTOCOL_MESSAGE_SUPPORT_H

#include "../protocol.h"
#include "../wire.h"

typedef unsigned MotorMessageId;

typedef enum {
    MOTOR_RESULT_OK = 0,
    MOTOR_RESULT_BAD_PAYLOAD = 1,
    MOTOR_RESULT_UNSUPPORTED_ID = 2,
    MOTOR_RESULT_INVALID_ARGUMENT = 3,
    MOTOR_RESULT_BUSY = 4,
    MOTOR_RESULT_FAULT_LATCHED = 5,
    MOTOR_RESULT_NOT_CALIBRATED = 6,
    MOTOR_RESULT_SEQUENCE_CONFLICT = 7,
    MOTOR_RESULT_STALE_SEQUENCE = 8,
    MOTOR_RESULT_NOT_SELECTED = 0xFF
} MotorResult;

typedef enum {
    MOTOR_FAULT_NONE = 0,
    MOTOR_FAULT_UART_RX = 1,
    MOTOR_FAULT_WORKER_TIMEOUT = 2,
    MOTOR_FAULT_START_TIMEOUT = 3,
    MOTOR_FAULT_POSITION_TIMEOUT = 4,
    MOTOR_FAULT_SHAFT_NOT_STOPPED = 5,
    MOTOR_FAULT_ENCODER_DIRECTION = 6,
    MOTOR_FAULT_NO_ENCODER_MOTION = 7,
    MOTOR_FAULT_DEMO_START_FAILED = 8
} MotorFault;

typedef enum {
    MOTOR_MODE_STOPPED = 0,
    MOTOR_MODE_DUTY = 1,
    MOTOR_MODE_SPEED = 2,
    MOTOR_MODE_POSITION = 3
} MotorMode;

enum {
    MOTOR_RESPONSE_ID_MIN = 0x80,
    MOTOR_PROTOCOL_AXES = 6,
    MOTOR_AXIS_MASK_LENGTH = 1,
    MOTOR_AXIS_MASK_ALL = (1U << MOTOR_PROTOCOL_AXES) - 1U,
    MOTOR_FLAG_COUNTS_CALIBRATED = 1U << 0,
    MOTOR_FLAG_SIGN_CALIBRATED = 1U << 1,
    MOTOR_FLAG_DRY_RUN = 1U << 2
};

typedef struct {
    int32_t value;
    uint32_t parameter;
} MotorCommandAxis;

typedef struct {
    MotorMessageId id;
    uint8_t scenario;
    uint8_t axis_mask;
    MotorCommandAxis axes[MOTOR_PROTOCOL_AXES];
} MotorCommand;

typedef enum {
    MOTOR_PAYLOAD_UNSUPPORTED,
    MOTOR_PAYLOAD_EMPTY,
    MOTOR_PAYLOAD_FIXED_BYTE,
    MOTOR_PAYLOAD_OPTIONAL_U8,
    MOTOR_PAYLOAD_AXES_EMPTY,
    MOTOR_PAYLOAD_AXES_I8,
    MOTOR_PAYLOAD_AXES_U16,
    MOTOR_PAYLOAD_AXES_TIMED_I8,
    MOTOR_PAYLOAD_AXES_ANGLE_LIMIT
} MotorPayloadLayout;

typedef struct {
    MotorPayloadLayout layout;
    uint8_t length;
    uint8_t fixed_byte;
} MotorCommandSpec;

/* Initialize the fields shared by all messages. */
static inline void MotorMessage_SetHeader(ProtocolFrame *frame, uint32_t sequence,
                                          MotorMessageId id, uint8_t length) {
    frame->sequence = sequence;
    frame->id = (uint8_t)id;
    frame->length = length;
}

/* Check that an incoming frame carries the specified message layout. */
static inline bool MotorMessage_Matches(const ProtocolFrame *frame, MotorMessageId id, uint8_t length) {
    return frame->id == id && frame->length == length;
}

#endif
