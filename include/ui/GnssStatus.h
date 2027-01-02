#pragma once

#include "ui/IScreen.h"
#include <stdint.h>

struct GnssStatusData
{
    double lat_deg = 35.718600;
    double lon_deg = 139.754000;
    float alt_m = 24.5f;
    float hdop = 0.85f;
    float speed_mps = 0.0f;
    float heading_deg = 0.0f;
    bool has_hdop = false;
    bool has_speed = false;
    bool has_heading = false;
    uint32_t satellites = 14;
    uint32_t fix_type = 3;
    bool telemetry_connected = false;
    uint32_t heartbeat_seq = 0;
};

struct GnssStatusUiConfig
{
    uint32_t no_fix_color = 0xFF5555;
    uint32_t fix_color = 0xFFB020;
    uint32_t fix_2d_color = 0x55AAFF;
    uint32_t fix_3d_color = 0x20FF7A;
};

class GnssStatusScreen : public IScreen
{
public:
    const char* getName() const override { return "GNSS Status"; }
    void onEnter(Arduino_GFX* gfx) override;
    void render(Arduino_GFX* gfx, const VehicleMetrics& metrics, bool force_redraw) override;
    void onExit(Arduino_GFX* gfx) override;
};

namespace lvgl_gnss_status
{
void init();
void show();
void hide();
void update(const GnssStatusData& data);
GnssStatusUiConfig& config();
}
