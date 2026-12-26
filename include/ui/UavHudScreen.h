#pragma once

#include "ui/IScreen.h"

class UavHudScreen : public IScreen
{
public:
    const char* getName() const override { return "UAV HUD"; }
    void onEnter(Arduino_GFX* gfx) override;
    void render(Arduino_GFX* gfx, const RideMetrics& metrics, bool force_redraw) override;
    void onExit(Arduino_GFX* gfx) override;
};
