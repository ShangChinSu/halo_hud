#pragma once

#include "ui/IScreen.h"


class RestReminderScreen : public IScreen
{
public:
    static constexpr int DEFAULT_INTERVAL_MIN = 40;
    static constexpr int DEFAULT_DISTANCE_KM = 15;
    static constexpr int MIN_LIMIT_MIN = 1;
    static constexpr int MAX_LIMIT_MIN = 180;
    static constexpr int MIN_DISTANCE_KM = 1;
    static constexpr int MAX_DISTANCE_KM = 100;

    const char* getName() const override { return "RestReminder"; }

    void onEnter(Arduino_GFX* gfx) override;
    void render(Arduino_GFX* gfx, const VehicleMetrics& metrics, bool force_redraw) override;
    void handleTouch(TouchGesture gesture, int16_t x, int16_t y) override;

    /**
     * @brief Advances the countdown in the background across all pages.
     * @return true on the exact tick when the reminder expires and enters alert state.
     */
    bool update();
    bool update(const VehicleMetrics& metrics);
    void setRideMetrics(RideMetrics* ride) { ride_metrics = ride; }

    bool isAlerting() const { return is_alerting; }
    bool isRunning() const { return is_running; }

private:
    enum class RestReminderState
    {
        PAUSED,
        RUNNING,
        ALERTING
    };

    void adjustTimeLimit(int direction);
    void adjustDistanceLimit(int direction);
    void toggleStartPause();
    void resetReminder();
    void drawButton(Arduino_GFX* gfx, int16_t x, int16_t y, int16_t w, int16_t h,
                    uint16_t fill_color, uint16_t border_color, uint16_t text_color,
                    const char* label, uint8_t text_size);

    int interval_min = DEFAULT_INTERVAL_MIN;
    int distance_km = DEFAULT_DISTANCE_KM;
    int32_t remaining_sec = DEFAULT_INTERVAL_MIN * 60;
    float remaining_m = DEFAULT_DISTANCE_KM * 1000.0f;
    bool is_running = false;
    bool is_alerting = false;
    uint32_t last_tick_ms = 0;
    RideMetrics* ride_metrics = nullptr;
    uint32_t last_elapsed_s = 0;
    float last_distance_m = 0.0f;

    // Render dirty-tracking state
    int32_t last_rendered_sec = -1;
    int last_rendered_interval = -1;
    char last_time_label[20] = {};
    char last_distance_label[20] = {};
    bool last_time_triggered = false;
    bool last_distance_triggered = false;
    int last_ring_segments = -1;
    RestReminderState last_rendered_state = RestReminderState::PAUSED;
    bool last_alert_flash = false;
    bool needs_full_redraw = false;
};
