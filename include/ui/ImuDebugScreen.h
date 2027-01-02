#pragma once

#include "ui/IScreen.h"

class ImuDebugScreen : public IScreen
{
public:
    const char* getName() const override { return "IMU Debug"; }
    void onEnter(Arduino_GFX* gfx) override;
    void render(Arduino_GFX* gfx, const VehicleMetrics& metrics, bool force_redraw) override;

private:
    float last_ax = 1e9f;
    float last_ay = 1e9f;
    float last_az = 1e9f;
    float last_gx = 1e9f;
    float last_gy = 1e9f;
    float last_gz = 1e9f;
    float last_temp = 1e9f;
    int last_rate_hz = -1;
};
