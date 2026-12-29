#pragma once

#include "ui/IScreen.h"
#include "ui/LvglDashboard.h"

class DashboardScreen : public IScreen
{
public:
    const char* getName() const override { return "Dashboard"; }

    void onEnter(Arduino_GFX* gfx) override;
    void render(Arduino_GFX* gfx, const VehicleMetrics& metrics, bool force_redraw) override;
    void handleGesture(TouchGesture gesture) override;
    void onExit(Arduino_GFX* gfx) override { lvgl_dashboard::hide(); }

    SpeedUiConfig& config() { return lvgl_dashboard::config(); }
};
