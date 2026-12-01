#ifndef MOTOR_PROTOCOL_MESSAGES_H
#define MOTOR_PROTOCOL_MESSAGES_H

#include "Types/set_duty.h"
#include "Types/move_relative.h"
#include "Types/move_absolute.h"
#include "Types/stop.h"
#include "Types/keepalive.h"
#include "Types/clear_fault.h"
#include "Types/set_speed.h"
#include "Types/set_encoder_counts.h"
#include "Types/set_encoder_sign.h"
#include "Types/zero_encoder.h"
#include "Types/start_demo.h"
#include "Types/ack.h"
#include "Types/motion_event.h"
#include "Types/motor_telemetry.h"

/* Report whether the command returns one result per motor. */
bool MotorMessage_IsBatch(MotorMessageId id);

/* Encode a command payload after checking that its fields fit the wire format. */
bool MotorMessage_EncodeCommand(const MotorCommand *command, uint32_t sequence, ProtocolFrame *frame);

/* Decode a command and validate its ID, length, and any fixed payload bytes. */
MotorResult MotorMessage_DecodeCommand(const ProtocolFrame *frame, MotorCommand *command);

#endif
