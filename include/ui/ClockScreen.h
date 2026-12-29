#pragma once

#include "ui/IScreen.h"
#include <time.h>


class ClockScreen : public IScreen
{
public:
    const char* getName() const override { return "Clock"; }

    void onEnter(Arduino_GFX* gfx) override;
    void render(Arduino_GFX* gfx, const VehicleMetrics& metrics, bool force_redraw) override;
    void handleGesture(TouchGesture gesture) override;

private:
    int last_hour = -1;
    int last_min = -1;
    int last_sec = -1;
    int last_day = -1;
    bool last_time_valid = false;
    int last_wifi_status = -1;
    uint8_t last_wifi_reason = 255;
    uint8_t last_battery = 255;
};
