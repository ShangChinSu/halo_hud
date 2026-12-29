#include "ui/GnssStatus.h"

void GnssStatusScreen::onEnter(Arduino_GFX* gfx)
{
    lvgl_gnss_status::show();
}

void GnssStatusScreen::render(Arduino_GFX* gfx, const VehicleMetrics& metrics, bool force_redraw)
{
    GnssStatusData data;
    data.lat_deg = metrics.gnss_lat_deg;
    data.lon_deg = metrics.gnss_lon_deg;
    data.alt_m = metrics.gnss_alt_m;
    data.hdop = metrics.gnss_hdop;
    data.speed_kph = metrics.speed_kph;
    data.heading_deg = metrics.heading_deg;
    data.satellites = metrics.gnss_satellites;
    data.fix_type = metrics.gnss_fix_type;
    lvgl_gnss_status::update(data);
}

void GnssStatusScreen::onExit(Arduino_GFX* gfx)
{
    lvgl_gnss_status::hide();
}
