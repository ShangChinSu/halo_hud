#include "ui/RestReminderScreen.h"
#include "ui/CircularWidgets.h"

namespace
{
constexpr int16_t TIME_MINUS_X = 22;
constexpr int16_t DIST_MINUS_X = 22;
constexpr int16_t TIME_PLUS_X = 180;
constexpr int16_t DIST_PLUS_X = 180;
constexpr int16_t STEP_BTN_W = 38;
constexpr int16_t STEP_BTN_H = 38;
constexpr int16_t START_X = 38;
constexpr int16_t START_Y = 164;
constexpr int16_t START_W = 72;
constexpr int16_t START_H = 34;
constexpr int16_t RESET_X = 130;
constexpr int16_t RESET_Y = 164;
constexpr int16_t RESET_W = 72;
constexpr int16_t RESET_H = 34;

bool inBox(int16_t px, int16_t py, int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    return px >= x0 && px <= x1 && py >= y0 && py <= y1;
}
}

void RestReminderScreen::onEnter(Arduino_GFX* gfx)
{
    last_rendered_sec = -1;
    last_rendered_interval = -1;
    last_ring_segments = -1;
    last_alert_flash = false;
    needs_full_redraw = true;
}

bool RestReminderScreen::update()
{
    if (!is_running)
    {
        return false;
    }

    if (ride_metrics == nullptr)
    {
        return false;
    }

    uint32_t elapsed_s = ride_metrics->rest_elapsed_s();
    float dist_m = ride_metrics->rest_dist_m();
    uint32_t limit_s = static_cast<uint32_t>(interval_min) * 60;
    float limit_m = static_cast<float>(distance_km) * 1000.0f;
    remaining_sec = static_cast<int32_t>(limit_s - elapsed_s);
    if (elapsed_s >= limit_s)
    {
        remaining_sec = 0;
    }
    remaining_m = limit_m - dist_m;
    if (dist_m >= limit_m)
    {
        remaining_m = 0.0f;
    }

    bool time_triggered = elapsed_s >= limit_s;
    bool distance_triggered = dist_m >= limit_m;
    if (time_triggered || distance_triggered)
    {
        if (!is_alerting)
        {
            is_alerting = true;
            is_running = false;
            return true;
        }
    }
    return false;
}

bool RestReminderScreen::update(const VehicleMetrics& metrics)
{
    if (ride_metrics != nullptr)
    {
        ride_metrics->elapsed = metrics.moving_time_sec;
        ride_metrics->distance = metrics.trip_distance_km * 1000.0f;
        ride_metrics->avg_speed = metrics.avg_speed_mps;
        ride_metrics->max_speed = metrics.max_speed_mps;
    }
    return update();
}

void RestReminderScreen::adjustTimeLimit(int direction)
{
    if (is_running)
    {
        return;
    }
    int next = interval_min + (direction > 0 ? 5 : -5);
    if (next < MIN_LIMIT_MIN) next = MIN_LIMIT_MIN;
    if (next > MAX_LIMIT_MIN) next = MAX_LIMIT_MIN;
    interval_min = next;
    if (ride_metrics != nullptr)
    {
        ride_metrics->rest_limit_min = static_cast<uint32_t>(interval_min);
    }
    remaining_sec = interval_min * 60;
    needs_full_redraw = true;
}

void RestReminderScreen::adjustDistanceLimit(int direction)
{
    if (is_running)
    {
        return;
    }
    int next = distance_km + (direction > 0 ? 5 : -5);
    if (next < MIN_DISTANCE_KM) next = MIN_DISTANCE_KM;
    if (next > MAX_DISTANCE_KM) next = MAX_DISTANCE_KM;
    distance_km = next;
    if (ride_metrics != nullptr)
    {
        ride_metrics->rest_limit_km = static_cast<uint32_t>(distance_km);
    }
    remaining_m = distance_km * 1000.0f;
    needs_full_redraw = true;
}

void RestReminderScreen::toggleStartPause()
{
    if (is_running)
    {
        is_running = false;
        return;
    }
    if (ride_metrics != nullptr)
    {
        ride_metrics->reset_rest();
        ride_metrics->rest_limit_min = static_cast<uint32_t>(interval_min);
        ride_metrics->rest_limit_km = static_cast<uint32_t>(distance_km);
    }
    is_alerting = false;
    is_running = true;
    remaining_sec = interval_min * 60;
    remaining_m = distance_km * 1000.0f;
    last_tick_ms = millis();
    needs_full_redraw = true;
}

void RestReminderScreen::resetReminder()
{
    if (ride_metrics != nullptr)
    {
        ride_metrics->reset_rest();
    }
    is_running = false;
    is_alerting = false;
    remaining_sec = interval_min * 60;
    remaining_m = distance_km * 1000.0f;
    needs_full_redraw = true;
}

void RestReminderScreen::handleTouch(TouchGesture gesture, int16_t x, int16_t y)
{
    if (gesture != TouchGesture::TAP && gesture != TouchGesture::DOUBLE_TAP)
    {
        return;
    }

    if (inBox(x, y, 10, 58, 66, 112))
    {
        adjustTimeLimit(-1);
    }
    else if (inBox(x, y, 174, 58, 230, 112))
    {
        adjustTimeLimit(+1);
    }
    else if (inBox(x, y, 10, 108, 66, 162))
    {
        adjustDistanceLimit(-1);
    }
    else if (inBox(x, y, 174, 108, 230, 162))
    {
        adjustDistanceLimit(+1);
    }
    else if (inBox(x, y, 30, 156, 118, 206))
    {
        toggleStartPause();
    }
    else if (inBox(x, y, 122, 156, 210, 206))
    {
        resetReminder();
    }
}

void RestReminderScreen::drawButton(Arduino_GFX* gfx, int16_t x, int16_t y, int16_t w, int16_t h,
                             uint16_t fill_color, uint16_t border_color, uint16_t text_color,
                             const char* label, uint8_t text_size)
{
    gfx->fillRoundRect(x, y, w, h, 8, fill_color);
    gfx->drawRoundRect(x, y, w, h, 8, border_color);
    int16_t len = static_cast<int16_t>(strlen(label));
    int16_t tx = x + (w - len * 6 * text_size) / 2;
    int16_t ty = y + (h - 8 * text_size) / 2;
    gfx->setTextColor(text_color, fill_color);
    gfx->setTextSize(text_size);
    gfx->setCursor(tx, ty);
    gfx->print(label);
}

void RestReminderScreen::render(Arduino_GFX* gfx, const VehicleMetrics& metrics, bool force_redraw)
{
    if (ride_metrics != nullptr)
    {
        interval_min = ride_metrics->rest_limit_min > 0
            ? static_cast<int>(ride_metrics->rest_limit_min) : interval_min;
        distance_km = ride_metrics->rest_limit_km > 0
            ? static_cast<int>(ride_metrics->rest_limit_km) : distance_km;
        ride_metrics->elapsed = metrics.moving_time_sec;
        ride_metrics->distance = metrics.trip_distance_km * 1000.0f;
    }

    update();

    bool flash = is_alerting && ((millis() / 500) % 2 == 0);
    bool redraw = force_redraw || needs_full_redraw;
    needs_full_redraw = false;
    RestReminderState state = is_alerting ? RestReminderState::ALERTING
                     : (is_running ? RestReminderState::RUNNING : RestReminderState::PAUSED);
    uint32_t elapsed_s = ride_metrics != nullptr ? ride_metrics->rest_elapsed_s() : 0;
    float elapsed_m = ride_metrics != nullptr ? ride_metrics->rest_dist_m() : 0.0f;
    bool time_triggered = elapsed_s >= static_cast<uint32_t>(interval_min) * 60;
    bool distance_triggered = elapsed_m >= static_cast<float>(distance_km) * 1000.0f;

    if (redraw)
    {
        gfx->fillScreen(BLACK);
        gfx->setTextColor(ORANGE, BLACK);
        gfx->setTextSize(2);
        gfx->setCursor(66, 22);
        gfx->print("REST TIMER");
        gfx->drawFastHLine(45, 48, 150, DARKGREY);
        drawButton(gfx, RESET_X, RESET_Y, RESET_W, RESET_H, 0x18E3, RED, WHITE, "RESET", 2);
        drawButton(gfx, START_X, START_Y, START_W, START_H,
                   is_running ? 0x8200 : 0x03E0,
                   is_running ? ORANGE : GREEN,
                   WHITE, is_running ? "PAUSE" : "START", 2);
        ui::drawPageDots(gfx, 3, 4, ORANGE);
    }

    if (redraw || last_rendered_interval != interval_min || last_alert_flash != flash ||
        last_rendered_sec != elapsed_s || state != last_rendered_state)
    {
        for (int row = 0; row < 2; ++row)
        {
            int16_t y = row == 0 ? 58 : 108;
            bool triggered = row == 0 ? time_triggered : distance_triggered;
            uint16_t panel = triggered && flash ? RED : 0x18E3;
            uint16_t border = triggered ? (flash ? YELLOW : RED) : DARKGREY;
            gfx->fillRoundRect(64, y, 112, 50, 8, panel);
            gfx->drawRoundRect(64, y, 112, 50, 8, border);
            drawButton(gfx, row == 0 ? TIME_MINUS_X : DIST_MINUS_X, y + 6,
                       STEP_BTN_W, STEP_BTN_H, 0x18E3, LIGHTGREY, WHITE, "-", 3);
            drawButton(gfx, row == 0 ? TIME_PLUS_X : DIST_PLUS_X, y + 6,
                       STEP_BTN_W, STEP_BTN_H, 0x18E3, LIGHTGREY, WHITE, "+", 3);

            char buf[20];
            if (is_running && !is_alerting)
            {
                if (row == 0)
                {
                    uint32_t left = static_cast<uint32_t>(interval_min) * 60;
                    if (elapsed_s < left)
                    {
                        left -= elapsed_s;
                    }
                    else
                    {
                        left = 0;
                    }
                    snprintf(buf, sizeof(buf), "%02lu:%02lu",
                             static_cast<unsigned long>(left / 60),
                             static_cast<unsigned long>(left % 60));
                }
                else
                {
                    float left_km = static_cast<float>(distance_km) - elapsed_m / 1000.0f;
                    if (left_km < 0.0f) left_km = 0.0f;
                    snprintf(buf, sizeof(buf), "%.1f km", left_km);
                }
            }
            else
            {
                snprintf(buf, sizeof(buf), row == 0 ? "%d min" : "%d km",
                         row == 0 ? interval_min : distance_km);
            }

            int16_t tw = static_cast<int16_t>(strlen(buf) * 12);
            gfx->setTextColor(triggered && flash ? WHITE : (row == 0 ? CYAN : GREEN), panel);
            gfx->setTextSize(2);
            gfx->setCursor(120 - tw / 2, y + 16);
            gfx->print(buf);
        }

        if (redraw || state != last_rendered_state)
        {
            drawButton(gfx, START_X, START_Y, START_W, START_H,
                       is_running ? 0x8200 : 0x03E0,
                       is_running ? ORANGE : GREEN,
                       WHITE, is_running ? "PAUSE" : "START", 2);
        }
        last_rendered_sec = elapsed_s;
        last_rendered_interval = interval_min;
    }

    last_rendered_state = state;
    last_alert_flash = flash;
}
