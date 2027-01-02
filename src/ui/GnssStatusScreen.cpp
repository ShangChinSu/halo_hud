#include "ui/GnssStatus.h"

void GnssStatusScreen::onEnter(Arduino_GFX* gfx)
{
    lvgl_gnss_status::show();
}

void GnssStatusScreen::render(Arduino_GFX* gfx, const VehicleMetrics& metrics, bool force_redraw)
{
    GnssStatusData data;
    data.lat_deg = metrics.gnss.lat_deg;
    data.lon_deg = metrics.gnss.lon_deg;
    data.alt_m = metrics.gnss.alt_m;
    data.hdop = metrics.gnss.hdop;
    data.has_hdop = metrics.gnss.has_hdop;
    data.speed_mps = metrics.gnss.speed_mps;
    data.heading_deg = metrics.gnss.heading_deg;
    data.has_speed = metrics.gnss.has_speed;
    data.has_heading = metrics.gnss.has_heading;
    data.satellites = metrics.gnss.satellites;
    data.fix_type = metrics.gnss.fix_type;
    data.telemetry_connected = metrics.gnss.telemetry_connected;
    data.heartbeat_seq = metrics.heartbeat_seq;
    lvgl_gnss_status::update(data);
}

void GnssStatusScreen::onExit(Arduino_GFX* gfx)
{
    lvgl_gnss_status::hide();
}
