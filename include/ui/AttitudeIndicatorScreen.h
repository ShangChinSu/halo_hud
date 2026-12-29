#pragma once

#include "ui/IScreen.h"

class AttitudeIndicatorScreen : public IScreen
{
public:
    const char* getName() const override { return "Attitude Indicator"; }
    void onEnter(Arduino_GFX* gfx) override;
    void render(Arduino_GFX* gfx, const VehicleMetrics& metrics, bool force_redraw) override;
    void onExit(Arduino_GFX* gfx) override;
};
