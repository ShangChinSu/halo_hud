#pragma once

#include <Arduino_GFX_Library.h>
#include "hud_config.h"
#include "metrics.h"

struct SpeedUiConfig
{
    float speed_mid = HALO_SPEED_MID_KPH;
    float speed_high = HALO_SPEED_HIGH_KPH;
    float arc_max_speed = HALO_SPEED_ARC_MAX_KPH;
};

namespace lvgl_dashboard
{
void init(Arduino_GFX* gfx);
void show();
void hide();
void update(const RideMetrics& metrics);
SpeedUiConfig& config();
}
