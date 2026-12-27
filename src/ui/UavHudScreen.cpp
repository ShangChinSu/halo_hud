#include "ui/UavHudScreen.h"
#include "ui/UavHud.h"

void UavHudScreen::onEnter(Arduino_GFX* gfx)
{
    lvgl_uav_hud::set_mock_enabled(false);
    lvgl_uav_hud::show();
}

void UavHudScreen::render(Arduino_GFX* gfx, const RideMetrics& metrics, bool force_redraw)
{
    UavHudData data;
    data.roll_deg = metrics.roll_deg;
    data.pitch_deg = metrics.pitch_deg;
    data.heading_deg = metrics.heading_deg;
    data.alt_m = metrics.altitude_m;
    data.spd_mps = metrics.speed_mps;
    lvgl_uav_hud::update(data);
}

void UavHudScreen::onExit(Arduino_GFX* gfx)
{
    lvgl_uav_hud::set_mock_enabled(false);
    lvgl_uav_hud::hide();
}
