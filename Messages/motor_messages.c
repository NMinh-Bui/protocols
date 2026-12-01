#include "motor_messages.h"

static const MotorCommandSpec command_specs[] = {
    [MOTOR_MSG_SET_DUTY] = MOTOR_SET_DUTY_SPEC,
    [MOTOR_MSG_MOVE_RELATIVE] = MOTOR_MOVE_RELATIVE_SPEC,
    [MOTOR_MSG_STOP] = MOTOR_STOP_SPEC,
    [MOTOR_MSG_KEEPALIVE] = MOTOR_KEEPALIVE_SPEC,
    [MOTOR_MSG_GET_STATUS] = MOTOR_GET_STATUS_SPEC,
    [MOTOR_MSG_CLEAR_FAULT] = MOTOR_CLEAR_FAULT_SPEC,
    [MOTOR_MSG_SET_SPEED] = MOTOR_SET_SPEED_SPEC,
    [MOTOR_MSG_SET_ENCODER_COUNTS] = MOTOR_SET_ENCODER_COUNTS_SPEC,
    [MOTOR_MSG_SET_ENCODER_SIGN] = MOTOR_SET_ENCODER_SIGN_SPEC,
    [MOTOR_MSG_ZERO_ENCODER] = MOTOR_ZERO_ENCODER_SPEC,
    [MOTOR_MSG_START_DEMO] = MOTOR_START_DEMO_SPEC
};

/* Find the definition supplied by the selected command's header. */
static const MotorCommandSpec *find_spec(MotorMessageId id) {
    return id < sizeof command_specs / sizeof command_specs[0] &&
           command_specs[id].layout != MOTOR_PAYLOAD_UNSUPPORTED
        ? &command_specs[id] : NULL;
}

/* Check whether the command value fits its serialized field. */
static bool value_fits(MotorPayloadLayout layout, int32_t value) {
    switch (layout) {
    case MOTOR_PAYLOAD_MOTOR_I8:
        return value >= INT8_MIN && value <= INT8_MAX;
    case MOTOR_PAYLOAD_MOTOR_I16:
        return value >= INT16_MIN && value <= INT16_MAX;
    case MOTOR_PAYLOAD_MOTOR_U16:
        return value >= 0 && value <= UINT16_MAX;
    default:
        return true;
    }
}

/* Write a command using the layout associated with its message ID. */
bool MotorMessage_EncodeCommand(const MotorCommand *command, uint32_t sequence, ProtocolFrame *frame) {
    const MotorCommandSpec *spec = find_spec(command->id);
    if (!spec) {
        return false;
    }
    int32_t value = spec->length > 1U ? command->value : 0;
    if (!value_fits(spec->layout, value)) {
        return false;
    }
    MotorMessage_SetHeader(frame, sequence, command->id, spec->length);
    if (spec->layout == MOTOR_PAYLOAD_FIXED_BYTE) {
        frame->payload[0] = spec->fixed_byte;
    } else if (spec->layout != MOTOR_PAYLOAD_EMPTY) {
        frame->payload[0] = command->motor;
        if (spec->length > 1U) {
            Wire_Write(&frame->payload[1], spec->length - 1U, (uint64_t)value);
        }
    }
    return true;
}

/* Validate and decode the command payload before application-level checks. */
MotorResult MotorMessage_DecodeCommand(const ProtocolFrame *frame, MotorCommand *command) {
    const MotorCommandSpec *spec = find_spec(frame->id);
    if (!spec) {
        return MOTOR_RESULT_UNSUPPORTED_ID;
    }
    if (frame->length != spec->length ||
        (spec->layout == MOTOR_PAYLOAD_FIXED_BYTE && frame->payload[0] != spec->fixed_byte)) {
        return MOTOR_RESULT_BAD_PAYLOAD;
    }
    *command = (MotorCommand){.id = frame->id};
    if (spec->layout == MOTOR_PAYLOAD_EMPTY || spec->layout == MOTOR_PAYLOAD_FIXED_BYTE) {
        return MOTOR_RESULT_OK;
    }
    command->motor = frame->payload[0];
    if (spec->layout == MOTOR_PAYLOAD_MOTOR_U16) {
        command->value = (int32_t)Wire_ReadUnsigned(&frame->payload[1], 2);
    } else if (spec->length > 1U) {
        command->value = (int32_t)Wire_ReadSigned(&frame->payload[1], spec->length - 1U);
    }
    return MOTOR_RESULT_OK;
}
