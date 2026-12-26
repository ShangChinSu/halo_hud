#include "ui/UavHudScreen.h"
#include "ui/UavHud.h"

void UavHudScreen::onEnter(Arduino_GFX* gfx)
{
    lvgl_uav_hud::set_mock_enabled(true);
    lvgl_uav_hud::show();
}

void UavHudScreen::render(Arduino_GFX* gfx, const RideMetrics& metrics, bool force_redraw)
{
    lvgl_uav_hud::update_mock();
}

void UavHudScreen::onExit(Arduino_GFX* gfx)
{
    lvgl_uav_hud::set_mock_enabled(false);
    lvgl_uav_hud::hide();
}
