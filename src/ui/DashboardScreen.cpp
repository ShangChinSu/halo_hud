#include "ui/DashboardScreen.h"
#include "ui/LvglDashboard.h"

void DashboardScreen::onEnter(Arduino_GFX* gfx)
{
    lvgl_dashboard::show();
}

void DashboardScreen::render(Arduino_GFX* gfx, const VehicleMetrics& metrics, bool force_redraw)
{
    lvgl_dashboard::update(metrics);
}

void DashboardScreen::handleGesture(TouchGesture gesture)
{
    if (gesture == TouchGesture::TAP)
    {
        Serial.println("[DashboardScreen] TAP detected");
    }
}
