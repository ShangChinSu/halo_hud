#include "ui/AttitudeIndicatorScreen.h"
#include "ui/AttitudeIndicator.h"

void AttitudeIndicatorScreen::onEnter(Arduino_GFX* gfx)
{
    lvgl_attitude_indicator::set_mock_enabled(false);
    lvgl_attitude_indicator::show();
}

void AttitudeIndicatorScreen::render(Arduino_GFX* gfx, const VehicleMetrics& metrics, bool force_redraw)
{
    AttitudeIndicatorData data;
    data.roll_deg = metrics.roll_deg;
    data.pitch_deg = metrics.pitch_deg;
    data.heading_deg = metrics.heading_deg;
    data.alt_m = metrics.altitude_m;
    data.spd_mps = metrics.speed_mps;
    data.telemetry_connected = metrics.attitude_telemetry_connected;
    data.heartbeat_seq = metrics.heartbeat_seq;
    lvgl_attitude_indicator::update(data);
}

void AttitudeIndicatorScreen::onExit(Arduino_GFX* gfx)
{
    lvgl_attitude_indicator::set_mock_enabled(false);
    lvgl_attitude_indicator::hide();
}
