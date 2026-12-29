#pragma once

#include "ui/IScreen.h"


class TimerScreen : public IScreen
{
public:
    static constexpr int DEFAULT_INTERVAL_MIN = 40;
    static constexpr int MIN_INTERVAL_MIN = 1;
    static constexpr int MAX_INTERVAL_MIN = 90;

    const char* getName() const override { return "Timer"; }

    void onEnter(Arduino_GFX* gfx) override;
    void render(Arduino_GFX* gfx, const VehicleMetrics& metrics, bool force_redraw) override;
    void handleTouch(TouchGesture gesture, int16_t x, int16_t y) override;

    /**
     * @brief Advances the countdown in the background across all pages.
     * @return true on the exact tick when the reminder expires and enters alert state.
     */
    bool update();

    bool isAlerting() const { return is_alerting; }
    bool isRunning() const { return is_running; }

private:
    enum class TimerState
    {
        PAUSED,
        RUNNING,
        ALERTING
    };

    void adjustInterval(int direction);
    void toggleStartPause();
    void resetTimer();
    void drawButton(Arduino_GFX* gfx, int16_t x, int16_t y, int16_t w, int16_t h,
                    uint16_t fill_color, uint16_t border_color, uint16_t text_color,
                    const char* label, uint8_t text_size);

    int interval_min = DEFAULT_INTERVAL_MIN;
    int32_t remaining_sec = DEFAULT_INTERVAL_MIN * 60;
    bool is_running = false;
    bool is_alerting = false;
    uint32_t last_tick_ms = 0;

    // Render dirty-tracking state
    int32_t last_rendered_sec = -1;
    int last_rendered_interval = -1;
    int last_ring_segments = -1;
    TimerState last_rendered_state = TimerState::PAUSED;
    bool last_alert_flash = false;
    bool needs_full_redraw = false;
};
