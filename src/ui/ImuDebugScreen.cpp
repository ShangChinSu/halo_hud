#include "ui/ImuDebugScreen.h"
#include "ui/CircularWidgets.h"

#include <cstdio>
#include <cmath>
#include <cstring>

namespace
{
constexpr int kBarX = 38;
constexpr int kBarY[] = {68, 86, 104};
constexpr int kBarWidth = 120;
constexpr int kBarHeight = 16;

void drawGauge(Arduino_GFX* gfx, int y, float value, float limit,
               uint16_t fill_color, const char* axis)
{
    gfx->fillRect(kBarX, y, kBarWidth, kBarHeight, BLACK);

    float normalized = fabsf(value) / limit;
    if (normalized > 1.0f) normalized = 1.0f;
    int usable_width = kBarWidth - 8;
    int fill = static_cast<int>(usable_width * 0.5f * normalized);
    int center = kBarX + kBarWidth / 2;

    const int baseline_y = y + kBarHeight / 2;
    for (int segment_x = kBarX + 4; segment_x < kBarX + kBarWidth - 4; segment_x += 10)
    {
        if (segment_x >= center - 3 && segment_x <= center + 3)
        {
            continue;
        }
        gfx->drawFastHLine(segment_x, baseline_y, 5, DARKGREY);
    }
    gfx->drawLine(center, y + 2, center, y + kBarHeight - 3, fill_color);

    if (value < 0.0f)
    {
        gfx->fillRect(center - fill, y + 4, fill, kBarHeight - 8, fill_color);
    }
    else
    {
        gfx->fillRect(center, y + 4, fill, kBarHeight - 8, fill_color);
    }

    char text[24];
    snprintf(text, sizeof(text), "%s: %+.1f", axis, value);
    gfx->setTextColor(WHITE, BLACK);
    gfx->setTextSize(1);
    gfx->setCursor(164, y + 4);
    gfx->print(text);
}
}

void ImuDebugScreen::onEnter(Arduino_GFX* gfx)
{
    last_ax = last_ay = last_az = 1e9f;
    last_gx = last_gy = last_gz = 1e9f;
    last_temp = 1e9f;
    last_rate_hz = -1;
}

void ImuDebugScreen::render(Arduino_GFX* gfx, const VehicleMetrics& metrics, bool force_redraw)
{
    if (force_redraw)
    {
        gfx->fillScreen(BLACK);

        gfx->setTextColor(WHITE, BLACK);
        gfx->setTextSize(2);
        const char* title = "IMU DEBUG";
        gfx->setCursor(120 - (static_cast<int>(strlen(title)) * 6 * 2 / 2), 18);
        gfx->print(title);

        gfx->setTextColor(CYAN, BLACK);
        gfx->setTextSize(1);
        gfx->setCursor(90, 50);
        gfx->print("ACCEL (m/s)");

        gfx->setTextColor(ORANGE, BLACK);
        gfx->setTextSize(1);
        gfx->setCursor(84, 128);
        gfx->print("GYRO (rad/s)");
    }

    float rate_hz = 0.0f;
    if (metrics.imu.dt_sec > 0.0001f)
    {
        rate_hz = 1.0f / metrics.imu.dt_sec;
        if (rate_hz > 999.0f) rate_hz = 999.0f;
    }

    char rate_text[16];
    snprintf(rate_text, sizeof(rate_text), "%3dHz", static_cast<int>(rate_hz));
    if (force_redraw || fabsf(last_ax - metrics.imu.ax_mps2) >= 0.10f)
    {
        drawGauge(gfx, kBarY[0], metrics.imu.ax_mps2, 20.0f, CYAN, "X");
        last_ax = metrics.imu.ax_mps2;
    }
    if (force_redraw || fabsf(last_ay - metrics.imu.ay_mps2) >= 0.10f)
    {
        drawGauge(gfx, kBarY[1], metrics.imu.ay_mps2, 20.0f, CYAN, "Y");
        last_ay = metrics.imu.ay_mps2;
    }
    if (force_redraw || fabsf(last_az - metrics.imu.az_mps2) >= 0.10f)
    {
        drawGauge(gfx, kBarY[2], metrics.imu.az_mps2, 20.0f, CYAN, "Z");
        last_az = metrics.imu.az_mps2;
    }
    if (force_redraw || fabsf(last_gx - metrics.imu.gx_rps) >= 0.05f)
    {
        drawGauge(gfx, 140, metrics.imu.gx_rps, 5.0f, ORANGE, "X");
        last_gx = metrics.imu.gx_rps;
    }
    if (force_redraw || fabsf(last_gy - metrics.imu.gy_rps) >= 0.05f)
    {
        drawGauge(gfx, 158, metrics.imu.gy_rps, 5.0f, ORANGE, "Y");
        last_gy = metrics.imu.gy_rps;
    }
    if (force_redraw || fabsf(last_gz - metrics.imu.gz_rps) >= 0.05f)
    {
        drawGauge(gfx, 176, metrics.imu.gz_rps, 5.0f, ORANGE, "Z");
        last_gz = metrics.imu.gz_rps;
    }

    if (force_redraw || fabsf(last_temp - metrics.imu.temp_c) >= 0.10f ||
        last_rate_hz != static_cast<int>(rate_hz))
    {
        gfx->fillRect(38, 204, 164, 18, BLACK);
        char meta_temp[16];
        snprintf(meta_temp, sizeof(meta_temp), "TEMP %4.1fC", metrics.imu.temp_c);
        gfx->setTextColor(GREEN, BLACK);
        gfx->setTextSize(1);
        gfx->setCursor(62, 208);
        gfx->printf("%s", rate_text);
        gfx->setTextColor(LIGHTGREY, BLACK);
        gfx->setCursor(103, 208);
        gfx->printf("%s", meta_temp);
        last_temp = metrics.imu.temp_c;
        last_rate_hz = static_cast<int>(rate_hz);
    }
}
