#pragma once

#include <stddef.h>
#include <stdint.h>

namespace cobs_framing
{
    uint8_t crc8(const uint8_t *data, size_t length);

    size_t encode(const uint8_t *input, size_t input_length,
                  uint8_t *output, size_t output_capacity);

    bool decode(const uint8_t *encoded, size_t encoded_length,
                uint8_t *output, size_t output_capacity, size_t &output_length);

    // Payload + CRC-8 -> COBS. CRC is the default and optional for decode.
    size_t encodeWithCrc(const uint8_t *payload, size_t payload_length,
                         uint8_t *output, size_t output_capacity);
    bool decodeWithCrc(const uint8_t *encoded, size_t encoded_length,
                       uint8_t *output, size_t output_capacity, size_t &payload_length);
}
