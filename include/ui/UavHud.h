#pragma once

#include <stdbool.h>

struct UavHudData
{
    float roll_deg = 0.0f;
    float pitch_deg = 0.0f;
    float heading_deg = 0.0f;
    float alt_m = 0.0f;
    float spd_mps = 0.0f;
};

void update_uav_hud(const UavHudData& data);

namespace lvgl_uav_hud
{
void init();
void show();
void hide();
void update(const UavHudData& data);
void set_mock_enabled(bool enabled);
void update_mock();
}
