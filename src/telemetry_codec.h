#pragma once

#include "generated/telemetry.pb.h"
#include <stddef.h>
#include <stdint.h>

namespace telemetry_codec
{
    bool decode(const uint8_t *payload, size_t payload_length, bike_hud_TelemetryEnvelope &message);
}
