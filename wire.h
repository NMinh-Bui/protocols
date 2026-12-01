#ifndef MOTOR_PROTOCOL_WIRE_H
#define MOTOR_PROTOCOL_WIRE_H

#include <stdint.h>

/* Load up to eight bytes from a little-endian wire field. */
static inline uint64_t Wire_ReadUnsigned(const uint8_t *data, unsigned size) {
    uint64_t value = 0;
    for (unsigned i = 0; i < size; ++i) {
        value |= (uint64_t)data[i] << (8U * i);
    }
    return value;
}

/* Load a little-endian two's-complement field without an out-of-range cast. */
static inline int64_t Wire_ReadSigned(const uint8_t *data, unsigned size) {
    uint64_t value = Wire_ReadUnsigned(data, size);
    if (data[size - 1U] & 0x80U) {
        uint64_t mask = UINT64_MAX >> (64U - 8U * size);
        return -1 - (int64_t)(mask - value);
    }
    return (int64_t)value;
}

/* Store the low bytes of an integer in little-endian order. */
static inline void Wire_Write(uint8_t *data, unsigned size, uint64_t value) {
    for (unsigned i = 0; i < size; ++i) {
        data[i] = (uint8_t)value;
        value >>= 8U;
    }
}

#endif
