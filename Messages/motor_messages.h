#ifndef MOTOR_PROTOCOL_MESSAGES_H
#define MOTOR_PROTOCOL_MESSAGES_H

#include "set_duty.h"
#include "move_relative.h"
#include "stop.h"
#include "keepalive.h"
#include "get_status.h"
#include "clear_fault.h"
#include "set_speed.h"
#include "set_encoder_counts.h"
#include "set_encoder_sign.h"
#include "zero_encoder.h"
#include "start_demo.h"
#include "ack.h"
#include "motor_status.h"
#include "motion_event.h"

/* Encode a command payload after checking that its fields fit the wire format. */
bool MotorMessage_EncodeCommand(const MotorCommand *command, uint32_t sequence, ProtocolFrame *frame);

/* Decode a command and validate its ID, length, and any fixed payload bytes. */
MotorResult MotorMessage_DecodeCommand(const ProtocolFrame *frame, MotorCommand *command);

#endif
