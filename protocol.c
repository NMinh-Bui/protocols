#include "protocol.h"
#include "wire.h"
#include <string.h>

enum {
    LENGTH_OFFSET = 1,
    SEQUENCE_OFFSET = 2,
    ID_OFFSET = 6,
    PAYLOAD_OFFSET = 7
};

#define CRC_INITIAL 0xFFFFU

/* Accumulate one byte with the reflected CRC-16/MCRF4XX polynomial. */
static uint16_t Protocol_CrcStep(uint16_t crc, uint8_t byte) {
    crc ^= byte;
    for (unsigned bit = 0; bit < 8U; ++bit) {
        crc = (uint16_t)((crc >> 1U) ^ ((crc & 1U) ? 0x8408U : 0U));
    }
    return crc;
}

/* Calculate CRC over a contiguous buffer. */
uint16_t Protocol_Crc(const uint8_t *data, size_t size) {
    uint16_t crc = CRC_INITIAL;
    for (size_t i = 0; i < size; ++i) {
        crc = Protocol_CrcStep(crc, data[i]);
    }
    return crc;
}

/* Write the header, payload, and checksum in wire order. */
size_t Protocol_Encode(const ProtocolFrame *frame, uint8_t *output, size_t capacity) {
    size_t size = PROTOCOL_FRAME_OVERHEAD + frame->length;
    if (frame->length > PROTOCOL_MAX_PAYLOAD || capacity < size) {
        return 0;
    }
    output[0] = PROTOCOL_SOF;
    output[LENGTH_OFFSET] = frame->length;
    Wire_Write(&output[SEQUENCE_OFFSET], 4, frame->sequence);
    output[ID_OFFSET] = frame->id;
    memcpy(&output[PAYLOAD_OFFSET], frame->payload, frame->length);
    size_t crc_offset = PAYLOAD_OFFSET + frame->length;
    Wire_Write(&output[crc_offset], 2, Protocol_Crc(&output[LENGTH_OFFSET], crc_offset - LENGTH_OFFSET));
    return size;
}

/* Discard progress on an incomplete frame. */
void Protocol_Reset(ProtocolParser *parser) {
    parser->offset = 0;
}

/* Treat a marker at the current stream position as a possible new header. */
static void Protocol_SeekStart(ProtocolParser *parser, uint8_t byte) {
    parser->offset = byte == PROTOCOL_SOF ? LENGTH_OFFSET : 0U;
}

/* Decode one stream byte and publish only frames with a matching CRC. */
bool Protocol_PushByte(ProtocolParser *parser, uint8_t byte) {
    uint8_t offset = parser->offset;
    ProtocolFrame *frame = &parser->frame;
    if (offset == 0U) {
        Protocol_SeekStart(parser, byte);
        return false;
    }
    if (offset == LENGTH_OFFSET) {
        if (byte > PROTOCOL_MAX_PAYLOAD) {
            Protocol_SeekStart(parser, byte);
            return false;
        }
        frame->length = byte;
        frame->sequence = 0;
        parser->crc = CRC_INITIAL;
    } else if (offset < ID_OFFSET) {
        frame->sequence |= (uint32_t)byte << (8U * (offset - SEQUENCE_OFFSET));
    } else if (offset == ID_OFFSET) {
        frame->id = byte;
    } else if (offset < PAYLOAD_OFFSET + frame->length) {
        frame->payload[offset - PAYLOAD_OFFSET] = byte;
    } else if (offset == PAYLOAD_OFFSET + frame->length) {
        parser->received_crc = byte;
    } else {
        uint16_t received = (uint16_t)(parser->received_crc | (uint16_t)((uint16_t)byte << 8U));
        if (received == parser->crc) {
            Protocol_Reset(parser);
            return true;
        }
        Protocol_SeekStart(parser, byte);
        return false;
    }
    if (offset < PAYLOAD_OFFSET + frame->length) {
        parser->crc = Protocol_CrcStep(parser->crc, byte);
    }
    ++parser->offset;
    return false;
}
