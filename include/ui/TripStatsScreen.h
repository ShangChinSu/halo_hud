#pragma once

#include "ui/IScreen.h"


class TripStatsScreen : public IScreen
{
public:
    const char* getName() const override { return "TripStats"; }

    void onEnter(Arduino_GFX* gfx) override;
    void render(Arduino_GFX* gfx, const VehicleMetrics& metrics, bool force_redraw) override;
    void handleGesture(TouchGesture gesture) override;
    void setMetrics(VehicleMetrics* metrics) { vehicle_metrics = metrics; }
    void setRideMetrics(RideMetrics* ride) { ride_metrics = ride; }

private:
    float last_avg = -1.0f;
    float last_max = -1.0f;
    float last_distance = -1.0f;
    uint32_t last_elapsed = UINT32_MAX;
    uint16_t last_cadence = 0xFFFF;
    uint8_t last_heart_rate = 0xFF;
    bool last_trip_available = false;
    bool last_speed_available = false;
    bool last_cadence_available = false;
    bool reset_flash = false;
    uint32_t reset_flash_until = 0;
    VehicleMetrics* vehicle_metrics = nullptr;
    RideMetrics* ride_metrics = nullptr;
};
