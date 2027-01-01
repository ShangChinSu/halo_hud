#include "ui/TripStatsScreen.h"
#include "ui/CircularWidgets.h"



void TripStatsScreen::onEnter(Arduino_GFX* gfx)
{
    last_avg = -1.0f;
    last_max = -1.0f;
    last_distance = -1.0f;
    last_elapsed = UINT32_MAX;
    last_cadence = 0xFFFF;
    last_heart_rate = 0xFF;
    last_trip_available = false;
    last_speed_available = false;
    last_cadence_available = false;
}


void TripStatsScreen::render(Arduino_GFX* gfx, const VehicleMetrics& metrics, bool force_redraw)
{
    if (reset_flash)
    {
        gfx->fillRect(50, 20, 140, 24, BLACK);
        gfx->setTextColor(((millis() / 250) % 2) == 0 ? CYAN : 0xFFE0, BLACK);
        gfx->setTextSize(2);
        gfx->setCursor(55, 24);
        gfx->print("TRIP STATS");
    }

    if (reset_flash && millis() >= reset_flash_until)
    {
        reset_flash = false;
        gfx->fillRect(50, 20, 140, 24, BLACK);
        gfx->setTextColor(0xFFE0, BLACK);
        gfx->setTextSize(2);
        gfx->setCursor(55, 24);
        gfx->print("TRIP STATS");
    }

    if (force_redraw)
    {
        gfx->fillScreen(BLACK);

        // Title
        gfx->setTextColor(0xFFE0, BLACK);
        gfx->setTextSize(2);
        gfx->setCursor(55, 24);
        gfx->print("TRIP STATS");

        gfx->drawFastHLine(45, 49, 150, 0x39E7);

        gfx->setTextColor(0xC618, BLACK);
        gfx->setTextSize(1);
        gfx->setCursor(45, 52);
        gfx->print("AVG SPEED:");
        gfx->setCursor(45, 78);
        gfx->print("MAX SPEED:");
        gfx->setCursor(45, 104);
        gfx->print("CADENCE:");
        gfx->setCursor(45, 130);
        gfx->print("HEART RATE:");
        gfx->setCursor(45, 156);
        gfx->print("DISTANCE:");
        gfx->setCursor(45, 182);
        gfx->print("ELAPSED:");

        ui::drawPageDots(gfx, 1, 4, 0xFFE0);
    }

    if (force_redraw || metrics.has_trip_stats != last_trip_available ||
        (metrics.has_trip_stats &&
         (abs(last_avg - metrics.avg_speed_mps * 3.6f) >= 0.05f ||
          abs(last_distance - metrics.trip_distance_km) >= 0.005f ||
          last_elapsed != metrics.moving_time_sec)))
    {
        last_trip_available = metrics.has_trip_stats;
        last_avg = metrics.avg_speed_mps * 3.6f;
        last_distance = metrics.trip_distance_km;
        last_elapsed = metrics.moving_time_sec;
        gfx->setTextColor(WHITE, BLACK);
        gfx->setTextSize(2);
        gfx->setCursor(45, 61);
        if (metrics.has_trip_stats)
        {
            gfx->printf("%.1f km/h  ", metrics.avg_speed_mps * 3.6f);
        }
        else
        {
            gfx->print("--        ");
        }
        gfx->setCursor(45, 165);
        if (metrics.has_trip_stats)
        {
            gfx->printf("%.2f km  ", metrics.trip_distance_km);
        }
        else
        {
            gfx->print("--        ");
        }
        gfx->setCursor(45, 191);
        if (metrics.has_trip_stats)
        {
            const uint32_t hours = metrics.moving_time_sec / 3600;
            const uint32_t minutes = (metrics.moving_time_sec / 60) % 60;
            const uint32_t seconds = metrics.moving_time_sec % 60;
            gfx->printf("%02lu:%02lu:%02lu  ",
                        static_cast<unsigned long>(hours),
                        static_cast<unsigned long>(minutes),
                        static_cast<unsigned long>(seconds));
        }
        else
        {
            gfx->print("--        ");
        }
    }

    if (force_redraw || metrics.has_speed != last_speed_available ||
        (metrics.has_speed && abs(last_max - metrics.max_speed_mps * 3.6f) >= 0.05f))
    {
        last_speed_available = metrics.has_speed;
        last_max = metrics.max_speed_mps * 3.6f;
        gfx->setTextColor(WHITE, BLACK);
        gfx->setTextSize(2);
        gfx->setCursor(45, 87);
        if (metrics.has_speed)
        {
            gfx->printf("%.1f km/h  ", metrics.max_speed_mps * 3.6f);
        }
        else
        {
            gfx->print("--        ");
        }
    }

    if (force_redraw || metrics.has_cadence != last_cadence_available ||
        (metrics.has_cadence && last_cadence != metrics.cadence_rpm))
    {
        last_cadence_available = metrics.has_cadence;
        last_cadence = metrics.cadence_rpm;
        gfx->setTextColor(WHITE, BLACK);
        gfx->setTextSize(2);
        gfx->setCursor(45, 113);
        if (metrics.has_cadence)
        {
            gfx->printf("%u rpm  ", metrics.cadence_rpm);
        }
        else
        {
            gfx->print("--        ");
        }
    }

    if (force_redraw || last_heart_rate != metrics.heart_rate_bpm)
    {
        last_heart_rate = metrics.heart_rate_bpm;
        gfx->setTextColor(WHITE, BLACK);
        gfx->setTextSize(2);
        gfx->setCursor(45, 139);
        if (metrics.heart_rate_bpm > 0)
        {
            gfx->printf("%u bpm  ", metrics.heart_rate_bpm);
        }
        else
        {
            gfx->print("--        ");
        }
    }
}


void TripStatsScreen::handleGesture(TouchGesture gesture)
{
    if (gesture == TouchGesture::TAP)
    {
        Serial.println("[TripStatsScreen] TAP detected");
    }
    else if (gesture == TouchGesture::LONG_PRESS)
    {
        if (ride_metrics != nullptr)
        {
            ride_metrics->reset_trip();
        }
        if (vehicle_metrics != nullptr)
        {
            vehicle_metrics->trip_distance_km = 0.0f;
            vehicle_metrics->moving_time_sec = 0;
            vehicle_metrics->avg_speed_mps = 0.0f;
            vehicle_metrics->max_speed_mps = 0.0f;
            vehicle_metrics->has_trip_stats = true;
            vehicle_metrics->has_speed = true;
        }
        reset_flash = true;
        reset_flash_until = millis() + 800;
        Serial.println("[TripStatsScreen] Trip stats reset");
    }
}
