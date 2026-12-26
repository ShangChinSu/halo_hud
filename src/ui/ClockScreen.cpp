#include "ui/ClockScreen.h"
#include "ui/CircularWidgets.h"
#include "app_wifi.h"
#include <WiFi.h>

using namespace colors;


void ClockScreen::onEnter(Arduino_GFX* gfx)
{
    last_hour        = -1;
    last_min         = -1;
    last_sec         = -1;
    last_day         = -1;
    last_time_valid  = false;
    last_wifi_status = -1;
    last_wifi_reason = 255;
    last_battery     = 255;
}


void ClockScreen::render(Arduino_GFX* gfx, const RideMetrics& metrics, bool force_redraw)
{
    // Retrieve system time safely
    time_t raw_time = time(nullptr);
    struct tm timeinfo = {};
    bool conv_ok = (localtime_r(&raw_time, &timeinfo) != nullptr);

    // If NTP has not synced yet, fallback to elapsed uptime as clock
    bool time_valid = conv_ok && (timeinfo.tm_year >= (2020 - 1900));
    uint32_t up_sec = millis() / 1000;
    int hour = time_valid ? timeinfo.tm_hour : ((up_sec / 3600) % 24);
    int min  = time_valid ? timeinfo.tm_min  : ((up_sec / 60) % 60);
    int sec  = time_valid ? timeinfo.tm_sec  : (up_sec % 60);
    if (sec < 0) sec = 0;
    if (sec > 59) sec = 59;
    int day  = time_valid ? timeinfo.tm_mday : 1;

    if (force_redraw)
    {
        gfx->fillScreen(BLACK);

        // Dividers
        gfx->drawFastHLine(45, 65, 150, DARKGREY);
        gfx->drawFastHLine(45, 160, 150, DARKGREY);

        // Page indicator dots at bottom (4 pages: 3rd active)
        ui::drawPageDots(gfx, 2, 4, GREEN);
    }

    bool validity_changed = (last_time_valid != time_valid);

    // Date header (Top, Y = 42)
    if (force_redraw || validity_changed || last_day != day)
    {
        last_day = day;
        char date_buf[24];
        if (time_valid && timeinfo.tm_wday >= 0 && timeinfo.tm_wday < 7 && timeinfo.tm_mon >= 0 && timeinfo.tm_mon < 12)
        {
            const char* days[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
            const char* months[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN", "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
            snprintf(date_buf, sizeof(date_buf), "%s, %s %02d",
                     days[timeinfo.tm_wday], months[timeinfo.tm_mon], timeinfo.tm_mday);
        }
        else
        {
            snprintf(date_buf, sizeof(date_buf), "CLOCK (LOCAL)");
        }

        if (!force_redraw && validity_changed)
        {
            gfx->fillRect(36, 40, 168, 18, BLACK);
        }

        gfx->setTextColor(LIGHTGREY, BLACK);
        gfx->setTextSize(2);
        int date_len = strlen(date_buf);
        int x_pos = 120 - (date_len * 6); // approx 12px per char width
        if (x_pos < 0) x_pos = 0;
        gfx->setCursor(x_pos, 42);
        gfx->print(date_buf);
    }

    // Main Time: HH:MM (Center, Y = 85, Large Font size 5)
    if (force_redraw || last_hour != hour || last_min != min)
    {
        last_hour = hour;
        last_min  = min;

        char time_buf[16];
        snprintf(time_buf, sizeof(time_buf), "%02d:%02d", hour, min);

        gfx->setTextColor(WHITE, BLACK);
        gfx->setTextSize(5);
        gfx->setCursor(45, 85);
        gfx->print(time_buf);
    }

    // Seconds: circular outer ring indicator + :SS readout
    if (force_redraw || last_sec != sec)
    {
        if (force_redraw)
        {
            for (int i = 0; i < 60; ++i)
            {
                ui::drawRingSegment(gfx, i, (i <= sec) ? GREEN : DARKGREY);
            }
        }
        else if (sec > last_sec)
        {
            for (int i = last_sec + 1; i <= sec; ++i)
            {
                ui::drawRingSegment(gfx, i, GREEN);
            }
        }
        else
        {
            // Wrapped around to the start of a new minute
            for (int i = sec + 1; i <= last_sec; ++i)
            {
                ui::drawRingSegment(gfx, i, DARKGREY);
            }
            for (int i = 0; i <= sec; ++i)
            {
                ui::drawRingSegment(gfx, i, GREEN);
            }
        }

        last_sec = sec;

        char sec_buf[16];
        snprintf(sec_buf, sizeof(sec_buf), ":%02d", sec);

        gfx->setTextColor(GREEN, BLACK);
        gfx->setTextSize(2);
        gfx->setCursor(105, 138);
        gfx->print(sec_buf);
    }

    // Bottom Information (Y = 175)
    int wifi_status = static_cast<int>(WiFi.status());
    uint8_t wifi_reason = wifi::lastDisconnectReason();
    bool wifi_connected = (wifi_status == WL_CONNECTED);
    if (force_redraw || validity_changed || last_wifi_status != wifi_status ||
        last_wifi_reason != wifi_reason || last_battery != metrics.battery_percent)
    {
        last_time_valid  = time_valid;
        last_wifi_status = wifi_status;
        last_wifi_reason = wifi_reason;
        last_battery     = metrics.battery_percent;

        gfx->setTextColor(LIGHTGREY, BLACK);
        gfx->setTextSize(1);
        gfx->setCursor(50, 175);
        gfx->printf("BAT: %d%% ", metrics.battery_percent);

        gfx->setTextColor(time_valid ? GREEN : (wifi_connected ? YELLOW : ORANGE), BLACK);
        gfx->setCursor(116, 175);
        if (time_valid)
        {
            gfx->print("NTP OK        ");
        }
        else if (wifi_connected)
        {
            gfx->print("WAIT NTP      ");
        }
        else
        {
            int8_t rssi = wifi::scannedRssi();
            if (rssi == 0)
            {
                gfx->print("NO 2.4G AP    ");
            }
            else if (wifi_reason != 0)
            {
                gfx->printf("W%d R%u %d   ", wifi_status, wifi_reason, static_cast<int>(rssi));
            }
            else
            {
                gfx->printf("NO WIFI:%d     ", wifi_status);
            }
        }
    }
}


void ClockScreen::handleGesture(TouchGesture gesture)
{
    if (gesture == TouchGesture::TAP)
    {
        Serial.println("[ClockScreen] TAP detected");
    }
}
