#include "motor_messages.h"

static const MotorCommandSpec command_specs[] = {
    [MOTOR_MSG_SET_DUTY] = MOTOR_SET_DUTY_SPEC,
    [MOTOR_MSG_MOVE_RELATIVE] = MOTOR_MOVE_RELATIVE_SPEC,
    [MOTOR_MSG_MOVE_ABSOLUTE] = MOTOR_MOVE_ABSOLUTE_SPEC,
    [MOTOR_MSG_STOP] = MOTOR_STOP_SPEC,
    [MOTOR_MSG_KEEPALIVE] = MOTOR_KEEPALIVE_SPEC,
    [MOTOR_MSG_CLEAR_FAULT] = MOTOR_CLEAR_FAULT_SPEC,
    [MOTOR_MSG_SET_SPEED] = MOTOR_SET_SPEED_SPEC,
    [MOTOR_MSG_SET_ENCODER_COUNTS] = MOTOR_SET_ENCODER_COUNTS_SPEC,
    [MOTOR_MSG_SET_ENCODER_SIGN] = MOTOR_SET_ENCODER_SIGN_SPEC,
    [MOTOR_MSG_ZERO_ENCODER] = MOTOR_ZERO_ENCODER_SPEC,
    [MOTOR_MSG_START_DEMO] = MOTOR_START_DEMO_SPEC
};

/* Find the definition supplied by the selected command's header. */
static const MotorCommandSpec *MotorMessage_FindSpec(MotorMessageId id) {
    return id < sizeof command_specs / sizeof command_specs[0] &&
           command_specs[id].layout != MOTOR_PAYLOAD_UNSUPPORTED
        ? &command_specs[id] : NULL;
}

/* Return whether this command uses the motor selection bitmap. */
static bool MotorMessage_IsBatchSpec(const MotorCommandSpec *spec) {
    return spec->layout >= MOTOR_PAYLOAD_AXES_EMPTY;
}

/* Array layouts return a result for each fixed motor position. */
bool MotorMessage_IsBatch(MotorMessageId id) {
    const MotorCommandSpec *spec = MotorMessage_FindSpec(id);
    return spec != NULL && MotorMessage_IsBatchSpec(spec);
}

/* Require at least one motor and leave the two upper bits reserved. */
static bool MotorMessage_IsAxisMaskValid(uint8_t mask) {
    return mask != 0U && (mask & ~MOTOR_AXIS_MASK_ALL) == 0U;
}

/* Write one motor record, checking only whether it fits the wire fields. */
static bool MotorMessage_EncodeAxis(MotorPayloadLayout layout, const MotorCommandAxis *axis, uint8_t *data) {
    int32_t value = axis->value;
    switch (layout) {
    case MOTOR_PAYLOAD_AXES_I8:
    case MOTOR_PAYLOAD_AXES_TIMED_I8:
        if (value < INT8_MIN || value > INT8_MAX) {
            return false;
        }
        data[0] = (uint8_t)value;
        if (layout == MOTOR_PAYLOAD_AXES_TIMED_I8) {
            Wire_Write(data + 1, 4, axis->parameter);
        }
        break;
    case MOTOR_PAYLOAD_AXES_U16:
        if (value < 0 || value > UINT16_MAX) {
            return false;
        }
        Wire_Write(data, 2, (uint16_t)value);
        break;
    case MOTOR_PAYLOAD_AXES_ANGLE_LIMIT:
        if (value < INT16_MIN || value > INT16_MAX || axis->parameter > UINT16_MAX) {
            return false;
        }
        Wire_Write(data, 2, (uint16_t)value);
        Wire_Write(data + 2, 2, axis->parameter);
        break;
    default:
        break;
    }
    return true;
}

/* Read one motor record; the application checks whether its values can be applied. */
static void MotorMessage_DecodeAxis(MotorPayloadLayout layout, const uint8_t *data, MotorCommandAxis *axis) {
    switch (layout) {
    case MOTOR_PAYLOAD_AXES_I8:
        axis->value = (int32_t)Wire_ReadSigned(data, 1);
        break;
    case MOTOR_PAYLOAD_AXES_TIMED_I8:
        axis->value = (int32_t)Wire_ReadSigned(data, 1);
        axis->parameter = (uint32_t)Wire_ReadUnsigned(data + 1, 4);
        break;
    case MOTOR_PAYLOAD_AXES_U16:
        axis->value = (int32_t)Wire_ReadUnsigned(data, 2);
        break;
    case MOTOR_PAYLOAD_AXES_ANGLE_LIMIT:
        axis->value = (int32_t)Wire_ReadSigned(data, 2);
        axis->parameter = (uint32_t)Wire_ReadUnsigned(data + 2, 2);
        break;
    default:
        break;
    }
}

/* Write the command and serialize any motor records in M1 through M6 order. */
bool MotorMessage_EncodeCommand(const MotorCommand *command, uint32_t sequence, ProtocolFrame *frame) {
    const MotorCommandSpec *spec = MotorMessage_FindSpec(command->id);
    if (!spec) {
        return false;
    }
    uint8_t length = spec->length;
    if (spec->layout == MOTOR_PAYLOAD_OPTIONAL_U8) {
        length = command->scenario == 0 ? 0U : spec->length;
        if (length != 0U) {
            frame->payload[0] = command->scenario;
        }
    } else if (spec->layout == MOTOR_PAYLOAD_FIXED_BYTE) {
        frame->payload[0] = spec->fixed_byte;
    } else if (MotorMessage_IsBatchSpec(spec)) {
        if (!MotorMessage_IsAxisMaskValid(command->axis_mask)) {
            return false;
        }
        frame->payload[0] = command->axis_mask;
        unsigned width = (length - MOTOR_AXIS_MASK_LENGTH) / MOTOR_PROTOCOL_AXES;
        for (unsigned i = 0; width != 0U && i < MOTOR_PROTOCOL_AXES; ++i) {
            uint8_t *record = &frame->payload[MOTOR_AXIS_MASK_LENGTH + i * width];
            if ((command->axis_mask & (1U << i)) != 0U) {
                if (!MotorMessage_EncodeAxis(spec->layout, &command->axes[i], record)) {
                    return false;
                }
            } else {
                Wire_Write(record, width, 0U);
            }
        }
    }
    MotorMessage_SetHeader(frame, sequence, command->id, length);
    return true;
}

/* Validate the payload layout before handing a command to the application. */
MotorResult MotorMessage_DecodeCommand(const ProtocolFrame *frame, MotorCommand *command) {
    const MotorCommandSpec *spec = MotorMessage_FindSpec(frame->id);
    if (!spec) {
        return MOTOR_RESULT_UNSUPPORTED_ID;
    }
    bool optional = spec->layout == MOTOR_PAYLOAD_OPTIONAL_U8;
    if ((frame->length != spec->length && !(optional && frame->length == 0U)) ||
        (spec->layout == MOTOR_PAYLOAD_FIXED_BYTE && frame->payload[0] != spec->fixed_byte)) {
        return MOTOR_RESULT_BAD_PAYLOAD;
    }
    *command = (MotorCommand){.id = frame->id};
    if (optional) {
        command->scenario = frame->length != 0U ? frame->payload[0] : 0;
    } else if (MotorMessage_IsBatchSpec(spec)) {
        command->axis_mask = frame->payload[0];
        if (!MotorMessage_IsAxisMaskValid(command->axis_mask)) {
            return MOTOR_RESULT_BAD_PAYLOAD;
        }
        unsigned width = (frame->length - MOTOR_AXIS_MASK_LENGTH) / MOTOR_PROTOCOL_AXES;
        for (unsigned i = 0; width != 0U && i < MOTOR_PROTOCOL_AXES; ++i) {
            if ((command->axis_mask & (1U << i)) != 0U) {
                MotorMessage_DecodeAxis(spec->layout, &frame->payload[MOTOR_AXIS_MASK_LENGTH + i * width],
                            &command->axes[i]);
            }
        }
    }
    return MOTOR_RESULT_OK;
}
