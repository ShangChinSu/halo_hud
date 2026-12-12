#include "ui/TimerScreen.h"
#include "ui/CircularWidgets.h"

using namespace colors;


namespace
{

// Button geometry (240x240 circular safe bounds)
constexpr int16_t MINUS_X = 22;
constexpr int16_t MINUS_Y = 78;
constexpr int16_t STEP_BTN_W = 38;
constexpr int16_t STEP_BTN_H = 38;

constexpr int16_t PLUS_X = 180;
constexpr int16_t PLUS_Y = 78;

constexpr int16_t START_X = 38;
constexpr int16_t START_Y = 144;
constexpr int16_t START_W = 80;
constexpr int16_t START_H = 38;

constexpr int16_t RESET_X = 126;
constexpr int16_t RESET_Y = 144;
constexpr int16_t RESET_W = 76;
constexpr int16_t RESET_H = 38;

constexpr int16_t RING_SEGMENTS = 60;

bool inBox(int16_t px, int16_t py, int16_t x0, int16_t y0, int16_t x1, int16_t y1)
{
    return (px >= x0 && px <= x1 && py >= y0 && py <= y1);
}

} // namespace


void TimerScreen::onEnter(Arduino_GFX* gfx)
{
    last_rendered_sec      = -1;
    last_rendered_interval = -1;
    last_ring_segments     = -1;
    last_alert_flash       = false;
    needs_full_redraw      = false;
}


bool TimerScreen::update()
{
    if (!is_running || is_alerting)
    {
        return false;
    }

    uint32_t now = millis();
    if (now - last_tick_ms < 1000)
    {
        return false;
    }

    // Advance cleanly even if a frame took slightly over 1s
    uint32_t elapsed_sec = (now - last_tick_ms) / 1000;
    last_tick_ms += elapsed_sec * 1000;

    if (remaining_sec > static_cast<int32_t>(elapsed_sec))
    {
        remaining_sec -= static_cast<int32_t>(elapsed_sec);
        return false;
    }

    remaining_sec = 0;
    is_running    = false;
    is_alerting   = true;
    return true;
}


void TimerScreen::adjustInterval(int direction)
{
    int prev_interval = interval_min;

    if (direction > 0)
    {
        if (interval_min < 5)
        {
            interval_min = 5;
        }
        else if (interval_min < MAX_INTERVAL_MIN)
        {
            interval_min += 5;
        }
    }
    else if (direction < 0)
    {
        if (interval_min > 5)
        {
            interval_min -= 5;
        }
        else
        {
            interval_min = MIN_INTERVAL_MIN;
        }
    }

    if (interval_min == prev_interval)
    {
        return;
    }

    int32_t delta_sec = static_cast<int32_t>(interval_min - prev_interval) * 60;
    if (is_alerting)
    {
        is_alerting   = false;
        is_running    = false;
        remaining_sec = static_cast<int32_t>(interval_min) * 60;
    }
    else if (is_running || remaining_sec < static_cast<int32_t>(prev_interval) * 60)
    {
        remaining_sec += delta_sec;
        if (remaining_sec < 1)
        {
            remaining_sec = 1;
        }
        int32_t max_sec = static_cast<int32_t>(interval_min) * 60;
        if (remaining_sec > max_sec)
        {
            remaining_sec = max_sec;
        }
    }
    else
    {
        remaining_sec = static_cast<int32_t>(interval_min) * 60;
    }

    last_ring_segments = -1;
}


void TimerScreen::toggleStartPause()
{
    if (is_alerting)
    {
        // Acknowledge reminder and immediately start next interval
        is_alerting   = false;
        remaining_sec = static_cast<int32_t>(interval_min) * 60;
        is_running    = true;
        last_tick_ms  = millis();
        last_ring_segments = -1;
        return;
    }

    if (is_running)
    {
        is_running = false;
    }
    else
    {
        if (remaining_sec <= 0)
        {
            remaining_sec = static_cast<int32_t>(interval_min) * 60;
        }
        is_running   = true;
        last_tick_ms = millis();
    }
}


void TimerScreen::resetTimer()
{
    is_running    = false;
    is_alerting   = false;
    remaining_sec = static_cast<int32_t>(interval_min) * 60;
    last_ring_segments = -1;
}


void TimerScreen::handleTouch(TouchGesture gesture, int16_t x, int16_t y)
{
    if (gesture != TouchGesture::TAP && gesture != TouchGesture::DOUBLE_TAP)
    {
        return;
    }

    Serial.printf("[TimerScreen] TAP at (%d, %d)\n", x, y);

    if (inBox(x, y, 10, 65, 66, 130))
    {
        adjustInterval(-1);
    }
    else if (inBox(x, y, 174, 65, 230, 130))
    {
        adjustInterval(+1);
    }
    else if (inBox(x, y, 25, 136, 120, 196))
    {
        toggleStartPause();
    }
    else if (inBox(x, y, 120, 136, 215, 196))
    {
        resetTimer();
    }
    else if (is_alerting && inBox(x, y, 66, 40, 174, 135))
    {
        // Tapping the alert hint in the center acknowledges & starts next cycle
        toggleStartPause();
    }
}


void TimerScreen::drawButton(Arduino_GFX* gfx, int16_t x, int16_t y, int16_t w, int16_t h,
                             uint16_t fill_color, uint16_t border_color, uint16_t text_color,
                             const char* label, uint8_t text_size)
{
    gfx->fillRoundRect(x, y, w, h, 8, fill_color);
    gfx->drawRoundRect(x, y, w, h, 8, border_color);

    int16_t len = static_cast<int16_t>(strlen(label));
    int16_t char_w = 6 * text_size;
    int16_t char_h = 8 * text_size;
    int16_t tx = x + (w - len * char_w) / 2;
    int16_t ty = y + (h - char_h) / 2;

    gfx->setTextColor(text_color, fill_color);
    gfx->setTextSize(text_size);
    gfx->setCursor(tx, ty);
    gfx->print(label);
}


void TimerScreen::render(Arduino_GFX* gfx, const RideMetrics& metrics, bool force_redraw)
{
    bool redraw = force_redraw || needs_full_redraw;
    needs_full_redraw = false;

    TimerState state = is_alerting ? TimerState::ALERTING
                     : (is_running ? TimerState::RUNNING : TimerState::PAUSED);
    bool flash = is_alerting ? (((millis() / 500) % 2) == 0) : false;

    if (redraw)
    {
        gfx->fillScreen(BLACK);

        // Top divider & +/- buttons
        gfx->drawFastHLine(45, 56, 150, DARKGREY);
        drawButton(gfx, MINUS_X, MINUS_Y, STEP_BTN_W, STEP_BTN_H, 0x18E3, LIGHTGREY, WHITE, "-", 3);
        drawButton(gfx, PLUS_X,  PLUS_Y,  STEP_BTN_W, STEP_BTN_H, 0x18E3, LIGHTGREY, WHITE, "+", 3);

        // Static Reset button
        drawButton(gfx, RESET_X, RESET_Y, RESET_W, RESET_H, 0x18E3, RED, WHITE, "RESET", 2);

        // Bottom 4-page dots (4th dot active)
        ui::drawPageDots(gfx, 3, 4, ORANGE);
    }

    // Outer progress ring (60 segments)
    int32_t total_sec = static_cast<int32_t>(interval_min) * 60;
    int target_segments = 0;
    if (is_alerting)
    {
        target_segments = RING_SEGMENTS;
    }
    else if (total_sec > 0 && remaining_sec > 0)
    {
        target_segments = static_cast<int>((remaining_sec * RING_SEGMENTS + total_sec - 1) / total_sec);
        if (target_segments > RING_SEGMENTS) target_segments = RING_SEGMENTS;
    }

    uint16_t ring_color = ORANGE;
    if (is_alerting)
    {
        ring_color = flash ? CYAN : RED;
    }
    else if (is_running)
    {
        ring_color = GREEN;
    }

    bool state_changed = (last_rendered_state != state);
    bool flash_changed = (is_alerting && (last_alert_flash != flash));

    if (redraw || last_ring_segments < 0 || state_changed || flash_changed)
    {
        for (int i = 0; i < RING_SEGMENTS; ++i)
        {
            ui::drawRingSegment(gfx, i, (i < target_segments) ? ring_color : DARKGREY);
        }
        last_ring_segments = target_segments;
    }
    else if (target_segments != last_ring_segments)
    {
        if (target_segments > last_ring_segments)
        {
            for (int i = last_ring_segments; i < target_segments; ++i)
            {
                ui::drawRingSegment(gfx, i, ring_color);
            }
        }
        else
        {
            for (int i = target_segments; i < last_ring_segments; ++i)
            {
                ui::drawRingSegment(gfx, i, DARKGREY);
            }
        }
        last_ring_segments = target_segments;
    }

    // Top Header (y = 32)
    if (redraw || state_changed || flash_changed)
    {
        gfx->fillRect(42, 28, 156, 22, BLACK);
        gfx->setTextSize(2);
        if (is_alerting)
        {
            gfx->setTextColor(flash ? CYAN : WHITE, BLACK);
            gfx->setCursor(72, 32);
            gfx->print("HYDRATE!");
        }
        else
        {
            gfx->setTextColor(ORANGE, BLACK);
            gfx->setCursor(60, 32);
            gfx->print("REST TIMER");
        }
    }

    // Center Countdown MM:SS & Hint Line
    if (redraw || state_changed || flash_changed ||
        last_rendered_sec != remaining_sec || last_rendered_interval != interval_min)
    {
        last_rendered_sec      = remaining_sec;
        last_rendered_interval = interval_min;

        if (is_alerting)
        {
            // Clear center area cleanly before flashing hint
            gfx->fillRect(64, 72, 112, 60, BLACK);

            gfx->setTextColor(flash ? CYAN : YELLOW, BLACK);
            gfx->setTextSize(2);
            gfx->setCursor(90, 76);
            gfx->print("DRINK");
            gfx->setCursor(84, 96);
            gfx->print("WATER!");

            gfx->setTextColor(LIGHTGREY, BLACK);
            gfx->setTextSize(1);
            gfx->setCursor(87, 120);
            gfx->print("TAKE A REST");
        }
        else
        {
            if (state_changed)
            {
                gfx->fillRect(64, 72, 112, 60, BLACK);
            }

            int mins = static_cast<int>(remaining_sec / 60);
            int secs = static_cast<int>(remaining_sec % 60);

            char buf[16];
            snprintf(buf, sizeof(buf), "%02d:%02d", mins, secs);

            gfx->setTextColor(is_running ? WHITE : LIGHTGREY, BLACK);
            gfx->setTextSize(3);
            gfx->setCursor(75, 84);
            gfx->print(buf);

            // Interval / status sub-label
            gfx->fillRect(66, 116, 108, 12, BLACK);
            gfx->setTextColor(is_running ? GREEN : ORANGE, BLACK);
            gfx->setTextSize(1);
            gfx->setCursor(84, 118);
            gfx->printf("EVERY %2d MIN", interval_min);
        }
    }

    // Start / Pause / Next button
    if (redraw || state_changed)
    {
        if (is_alerting)
        {
            drawButton(gfx, START_X, START_Y, START_W, START_H, 0x03EF, CYAN, WHITE, "NEXT", 2);
        }
        else if (is_running)
        {
            drawButton(gfx, START_X, START_Y, START_W, START_H, 0x8200, ORANGE, WHITE, "PAUSE", 2);
        }
        else
        {
            drawButton(gfx, START_X, START_Y, START_W, START_H, 0x03E0, GREEN, WHITE, "START", 2);
        }
    }

    last_rendered_state = state;
    last_alert_flash    = flash;
}
