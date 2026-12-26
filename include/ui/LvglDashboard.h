#pragma once

#include <Arduino_GFX_Library.h>
#include "metrics.h"

struct SpeedUiConfig
{
    float speed_mid = 10.0f;
    float speed_high = 25.0f;
    float arc_max_speed = 35.0f;
};

namespace lvgl_dashboard
{
void init(Arduino_GFX* gfx);
void show();
void hide();
void update(const RideMetrics& metrics);
SpeedUiConfig& config();
}
