#pragma once

#include <stdbool.h>
#include <stdint.h>

struct AttitudeIndicatorData
{
    float roll_deg = 0.0f;
    float pitch_deg = 0.0f;
    float heading_deg = 0.0f;
    float alt_m = 0.0f;
    float spd_mps = 0.0f;
    bool telemetry_connected = false;
    uint32_t heartbeat_seq = 0;
};

void update_attitude_indicator(const AttitudeIndicatorData& data);

namespace lvgl_attitude_indicator
{
void init();
void show();
void hide();
void update(const AttitudeIndicatorData& data);
void set_mock_enabled(bool enabled);
void update_mock();
}
