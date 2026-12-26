#include "cobs_framing.h"

#include <string.h>

namespace cobs_framing
{
    uint8_t crc8(const uint8_t *data, size_t length)
    {
        uint8_t crc = 0;
        for (size_t i = 0; i < length; ++i)
        {
            crc ^= data[i];
            for (uint8_t bit = 0; bit < 8; ++bit)
            {
                crc = (crc & 0x80) ? static_cast<uint8_t>((crc << 1) ^ 0x07)
                                   : static_cast<uint8_t>(crc << 1);
            }
        }
        return crc;
    }

    size_t encode(const uint8_t *input, size_t input_length,
                  uint8_t *output, size_t output_capacity)
    {
        if (input == nullptr || output == nullptr || output_capacity == 0)
        {
            return 0;
        }

        size_t read_index = 0;
        size_t write_index = 1;
        size_t code_index = 0;
        uint8_t code = 1;

        while (read_index < input_length)
        {
            if (input[read_index] == 0)
            {
                output[code_index] = code;
                code = 1;
                if (write_index >= output_capacity)
                {
                    return 0;
                }
                code_index = write_index++;
                read_index++;
            }
            else
            {
                if (write_index >= output_capacity)
                {
                    return 0;
                }
                output[write_index++] = input[read_index++];
                code++;
                if (code == 0xFF)
                {
                    output[code_index] = code;
                    code = 1;
                    code_index = write_index++;
                }
            }
        }

        if (code_index >= output_capacity)
        {
            return 0;
        }
        output[code_index] = code;
        return write_index;
    }

    bool decode(const uint8_t *encoded, size_t encoded_length,
                uint8_t *output, size_t output_capacity, size_t &output_length)
    {
        output_length = 0;
        if (encoded == nullptr || output == nullptr || encoded_length == 0)
        {
            return false;
        }

        size_t read_index = 0;
        while (read_index < encoded_length)
        {
            uint8_t code = encoded[read_index++];
            if (code == 0)
            {
                return false;
            }
            for (uint8_t i = 1; i < code; ++i)
            {
                if (read_index >= encoded_length ||
                    output_length >= output_capacity)
                {
                    return false;
                }
                uint8_t value = encoded[read_index++];
                if (value == 0)
                {
                    return false;
                }
                output[output_length++] = value;
            }
            if (code != 0xFF && read_index < encoded_length)
            {
                if (output_length >= output_capacity)
                {
                    return false;
                }
                output[output_length++] = 0;
            }
        }
        return true;
    }

    size_t encodeWithCrc(const uint8_t *payload, size_t payload_length,
                         uint8_t *output, size_t output_capacity)
    {
        if (payload == nullptr || output == nullptr || payload_length > 255)
        {
            return 0;
        }

        uint8_t payload_with_crc[256];
        if (payload_length >= sizeof(payload_with_crc))
        {
            return 0;
        }
        memcpy(payload_with_crc, payload, payload_length);
        payload_with_crc[payload_length] = crc8(payload, payload_length);
        return encode(payload_with_crc, payload_length + 1, output, output_capacity);
    }

    bool decodeWithCrc(const uint8_t *encoded, size_t encoded_length,
                       uint8_t *output, size_t output_capacity, size_t &payload_length)
    {
        uint8_t decoded[256];
        size_t decoded_length = 0;
        if (!decode(encoded, encoded_length, decoded, sizeof(decoded), decoded_length) ||
            decoded_length < 2 || decoded_length > output_capacity + 1)
        {
            return false;
        }

        payload_length = decoded_length - 1;
        if (crc8(decoded, payload_length) != decoded[payload_length])
        {
            return false;
        }
        memcpy(output, decoded, payload_length);
        return true;
    }
}
