#pragma once

#include "ui/IScreen.h"


class TripStatsScreen : public IScreen
{
public:
    const char* getName() const override { return "TripStats"; }

    void onEnter(Arduino_GFX* gfx) override;
    void render(Arduino_GFX* gfx, const VehicleMetrics& metrics, bool force_redraw) override;
    void handleGesture(TouchGesture gesture) override;

private:
    float last_avg = -1.0f;
    float last_max = -1.0f;
    float last_distance = -1.0f;
    uint32_t last_elapsed = UINT32_MAX;
    uint16_t last_cadence = 0xFFFF;
    bool last_trip_available = false;
    bool last_speed_available = false;
    bool last_cadence_available = false;
};
