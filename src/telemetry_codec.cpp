#include "telemetry_codec.h"

#include <pb_decode.h>

namespace telemetry_codec
{
    bool decode(const uint8_t *payload, size_t payload_length, bike_hud_TelemetryEnvelope &message)
    {
        message = bike_hud_TelemetryEnvelope_init_zero;
        pb_istream_t stream = pb_istream_from_buffer(payload, payload_length);
        return pb_decode(&stream, bike_hud_TelemetryEnvelope_fields, &message);
    }
}
