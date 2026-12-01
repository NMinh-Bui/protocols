#ifndef MOTOR_PROTOCOL_H
#define MOTOR_PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define PROTOCOL_SOF             0xA5U
#define PROTOCOL_MAX_PAYLOAD     240U
#define PROTOCOL_FRAME_OVERHEAD  9U
#define PROTOCOL_MAX_FRAME_SIZE  (PROTOCOL_FRAME_OVERHEAD + PROTOCOL_MAX_PAYLOAD)

typedef struct {
    uint32_t sequence;
    uint8_t id;
    uint8_t length;
    uint8_t payload[PROTOCOL_MAX_PAYLOAD];
} ProtocolFrame;

typedef struct {
    ProtocolFrame frame;
    uint16_t crc;
    uint16_t received_crc;
    uint8_t offset;
} ProtocolParser;

/* Calculate CRC-16/MCRF4XX for a byte span. */
uint16_t Protocol_Crc(const uint8_t *data, size_t size);

/* Encode a complete frame and return its size, or zero if it does not fit. */
size_t Protocol_Encode(const ProtocolFrame *frame, uint8_t *output, size_t capacity);

/* Restart parsing at the next start marker. A zero-initialized parser is ready. */
void Protocol_Reset(ProtocolParser *parser);

/* Consume one byte and return true when a verified frame is available in parser->frame. */
bool Protocol_PushByte(ProtocolParser *parser, uint8_t byte);

#endif
