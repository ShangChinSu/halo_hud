#include "ui/LvglDashboard.h"
#include "ui/AttitudeIndicator.h"
#include "ui/GnssStatus.h"
#include "ui/TripStatsScreen.h"
#include "ui/ClockScreen.h"
#include "ui/RestReminderScreen.h"
#include "ui/ImuDebugScreen.h"
#include "metrics.h"

#include <lvgl.h>
#include <WiFi.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>

namespace
{

#pragma pack(push, 1)
struct BmpHeader
{
    uint16_t signature = 0x4D42;
    uint32_t file_size = 0;
    uint32_t reserved = 0;
    uint32_t pixel_offset = 54;
    uint32_t dib_size = 40;
    int32_t width = 240;
    int32_t height = 240;
    uint16_t planes = 1;
    uint16_t bpp = 24;
    uint32_t compression = 0;
    uint32_t image_size = 240 * 240 * 3;
    int32_t x_ppm = 2835;
    int32_t y_ppm = 2835;
    uint32_t colors_used = 0;
    uint32_t colors_important = 0;
};
#pragma pack(pop)

uint8_t expand5(uint16_t value)
{
    return static_cast<uint8_t>((value << 3) | (value >> 2));
}

uint8_t expand6(uint16_t value)
{
    return static_cast<uint8_t>((value << 2) | (value >> 4));
}

bool writeBmp(const std::string& path, const uint16_t* rgb565)
{
    FILE* file = std::fopen(path.c_str(), "wb");
    if (!file)
    {
        std::fprintf(stderr, "Failed to create %s\n", path.c_str());
        return false;
    }

    BmpHeader header;
    header.file_size = header.pixel_offset + header.image_size;
    std::fwrite(&header, sizeof(header), 1, file);

    for (int32_t y = 239; y >= 0; --y)
    {
        for (int32_t x = 0; x < 240; ++x)
        {
            float dx = static_cast<float>(x) - 119.5f;
            float dy = static_cast<float>(239 - y) - 119.5f;
            uint8_t red = 0;
            uint8_t green = 0;
            uint8_t blue = 0;

            if (dx * dx + dy * dy <= 120.0f * 120.0f)
            {
                uint16_t px = rgb565[y * 240 + x];
                red = expand5(px >> 11);
                green = expand6((px >> 5) & 0x3F);
                blue = expand5(px & 0x1F);
            }
            uint8_t bgr[3] = {blue, green, red};
            std::fwrite(bgr, sizeof(bgr), 1, file);
        }
    }

    std::fclose(file);
    return true;
}

void runLvglTicks(uint32_t count = 20)
{
    for (uint32_t i = 0; i < count; ++i)
    {
        lv_timer_handler();
    }
    lv_refr_now(lv_disp_get_default());
}

bool renderDashboard(const char* name, DashboardMode mode, const VehicleMetrics& metrics)
{
    lvgl_dashboard::setMode(mode);
    lvgl_dashboard::show();
    lvgl_dashboard::update(metrics);
    runLvglTicks();
    return writeBmp(name, lvgl_dashboard::headlessFramebuffer());
}

bool renderAttitude(const char* name)
{
    lvgl_attitude_indicator::show();
    AttitudeIndicatorData data;
    data.roll_deg = 12.0f;
    data.pitch_deg = -8.0f;
    data.heading_deg = 225.0f;
    data.alt_m = 1234.0f;
    data.spd_mps = 18.2f;
    data.telemetry_connected = true;
    data.heartbeat_seq = 4829;
    lvgl_attitude_indicator::update(data);
    runLvglTicks();
    return writeBmp(name, lvgl_dashboard::headlessFramebuffer());
}

bool renderGnss(const char* name)
{
    lvgl_gnss_status::show();
    GnssStatusData data;
    data.lat_deg = 35.718600;
    data.lon_deg = 139.754000;
    data.alt_m = 24.5f;
    data.hdop = 0.85f;
    data.speed_mps = 12.4f / 3.6f;
    data.heading_deg = 225.0f;
    data.has_hdop = true;
    data.has_speed = true;
    data.has_heading = true;
    data.satellites = 14;
    data.fix_type = 3;
    data.telemetry_connected = true;
    data.heartbeat_seq = 4829;
    lvgl_gnss_status::update(data);
    runLvglTicks();
    return writeBmp(name, lvgl_dashboard::headlessFramebuffer());
}

bool renderImuDebug(const char* name)
{
    VehicleMetrics data;
    data.imu.ax_mps2 = -0.1f;
    data.imu.ay_mps2 = 0.3f;
    data.imu.az_mps2 = 9.8f;
    data.imu.gx_rps = 0.0f;
    data.imu.gy_rps = 0.0f;
    data.imu.gz_rps = 0.0f;
    data.imu.temp_c = 32.0f;
    data.imu.dt_sec = 0.010f;
    data.imu.seq = 4829;

    Arduino_GFX gfx;
    ImuDebugScreen screen;
    screen.onEnter(&gfx);
    screen.render(&gfx, data, true);
    return writeBmp(name, gfx.framebuffer);
}

bool renderGfx(const char* name, Arduino_GFX& gfx, void (*render)(Arduino_GFX*, const VehicleMetrics&))
{
    VehicleMetrics metrics;
    metrics.speed_mps = 24.1f / 3.6f;
    metrics.avg_speed_mps = 18.7f / 3.6f;
    metrics.trip_distance_km = 42.18f;
    metrics.max_speed_mps = 24.0f / 3.6f;
    metrics.moving_time_sec = 7384;
    metrics.cadence_rpm = 92;
    metrics.has_trip_stats = true;
    metrics.has_speed = true;
    metrics.has_cadence = true;
    metrics.battery_percent = 87;
    render(&gfx, metrics);
    return writeBmp(name, gfx.framebuffer);
}

}

HeadlessSerial Serial;
WiFiClass WiFi;

namespace wifi
{
uint8_t lastDisconnectReason() { return 0; }
int8_t scannedRssi() { return -58; }
}

extern "C" uint32_t millis(void)
{
    static uint32_t virtual_millis = 0;
    virtual_millis += 16;
    return virtual_millis;
}

extern "C" uint32_t micros(void)
{
    static uint32_t virtual_micros = 0;
    virtual_micros += 16000;
    return virtual_micros;
}

int main(int argc, char** argv)
{
    std::filesystem::path output_dir = "build/ui-snapshots";
    if (argc > 1)
    {
        output_dir = argv[1];
    }
    std::filesystem::create_directories(output_dir);

    lvgl_dashboard::init(nullptr);

    VehicleMetrics bike;
    bike.speed_mps = 24.1f / 3.6f;
    bike.avg_speed_mps = 18.7f / 3.6f;
    bike.trip_distance_km = 42.18f;
    bike.gnss.fix_type = 3;
    bike.telemetry_connected = true;
    bike.heartbeat_seq = 4829;

    if (!renderDashboard((output_dir / "dashboard-bike.bmp").string().c_str(),
                         DashboardMode::Bike, bike))
    {
        return 1;
    }

    VehicleMetrics drone;
    drone.speed_mps = 62.0f / 3.6f;
    drone.gnss.fix_type = 3;
    drone.has_navigation = true;
    drone.distance_to_target_m = 1250.0f;
    drone.remaining_waypoints = 7;
    drone.telemetry_connected = true;
    drone.heartbeat_seq = 4829;

    if (!renderDashboard((output_dir / "dashboard-drone.bmp").string().c_str(),
                         DashboardMode::UAV, drone))
    {
        return 1;
    }

    lvgl_attitude_indicator::init();
    if (!renderAttitude((output_dir / "attitude.bmp").string().c_str()))
    {
        return 1;
    }

    lvgl_gnss_status::init();
    if (!renderGnss((output_dir / "gnss.bmp").string().c_str()))
    {
        return 1;
    }

    if (!renderImuDebug((output_dir / "imu-debug.bmp").string().c_str()))
    {
        return 1;
    }

    VehicleMetrics metrics;
    metrics.speed_mps = 24.1f / 3.6f;
    metrics.avg_speed_mps = 18.7f / 3.6f;
    metrics.trip_distance_km = 42.18f;
    metrics.max_speed_mps = 24.0f / 3.6f;
    metrics.moving_time_sec = 7384;
    metrics.cadence_rpm = 92;
    metrics.has_trip_stats = true;
    metrics.has_speed = true;
    metrics.has_cadence = true;
    metrics.battery_percent = 87;

    Arduino_GFX trip_gfx;
    TripStatsScreen trip;
    trip.onEnter(&trip_gfx);
    trip.render(&trip_gfx, metrics, true);
    if (!writeBmp((output_dir / "trip-stats.bmp").string().c_str(), trip_gfx.framebuffer))
    {
        return 1;
    }

    Arduino_GFX rest_reminder_gfx;
    RestReminderScreen rest_reminder;
    rest_reminder.onEnter(&rest_reminder_gfx);
    rest_reminder.render(&rest_reminder_gfx, metrics, true);
    if (!writeBmp((output_dir / "rest-reminder.bmp").string().c_str(), rest_reminder_gfx.framebuffer))
    {
        return 1;
    }

    Arduino_GFX clock_gfx;
    ClockScreen clock;
    clock.onEnter(&clock_gfx);
    clock.render(&clock_gfx, metrics, true);
    if (!writeBmp((output_dir / "clock.bmp").string().c_str(), clock_gfx.framebuffer))
    {
        return 1;
    }

    std::puts("Headless UI snapshots written successfully.");
    return 0;
}
