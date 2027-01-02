#include "ui/AttitudeIndicator.h"
#include "ui/LvglDashboard.h"
#include "ui/HeartbeatIndicator.h"

#include <lvgl.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

namespace
{
lv_obj_t* attitude_indicator_screen = nullptr;
lv_obj_t* sky = nullptr;
lv_obj_t* ground = nullptr;
lv_obj_t* horizon = nullptr;
lv_obj_t* ladder[5] = {};
lv_obj_t* reticle[5] = {};
lv_obj_t* ticks[24] = {};
lv_obj_t* cardinals[4] = {};
lv_obj_t* alt_label = nullptr;
lv_obj_t* alt_digits[4] = {};
lv_obj_t* alt_unit = nullptr;
lv_obj_t* spd_label = nullptr;
lv_obj_t* spd_digits[3] = {};
lv_obj_t* spd_unit = nullptr;

bool initialized = false;
bool mock_enabled = false;
uint32_t last_update_ms = 0;
AttitudeIndicatorData last_data;
AttitudeIndicatorData mock_data;
bool have_last_data = false;
char last_alt_text[16] = {};
char last_spd_text[16] = {};
lv_obj_t* heartbeat_line = nullptr;

lv_point_t line_points_2[2];
lv_point_t horizon_points[2];
lv_point_t ladder_points[5][2];
lv_point_t tick_points[24][2];
lv_point_t reticle_points[5][2];

struct Trig15
{
    float sin_value;
    float cos_value;
};

lv_coord_t clamp_coord(float value)
{
    if (!isfinite(value)) return 0;
    if (value < -240.0f) return -240;
    if (value > 480.0f) return 480;
    return (lv_coord_t)lroundf(value);
}

float wrap_heading(float heading)
{
    if (!isfinite(heading)) return 0.0f;
    while (heading < 0.0f) heading += 360.0f;
    while (heading >= 360.0f) heading -= 360.0f;
    return heading;
}

lv_color_t attitude_indicator_color(uint32_t rgb)
{
    return lv_color_hex(rgb);
}

void set_shadow_free(lv_obj_t* obj)
{
    lv_obj_set_style_shadow_width(obj, 0, 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
}

void style_text_pill(lv_obj_t* label, const lv_font_t* font)
{
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_white(), 0);
    lv_obj_set_style_bg_color(label, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(label, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(label, 2, 0);
    lv_obj_set_style_pad_hor(label, 4, 0);
    lv_obj_set_style_pad_ver(label, 2, 0);
    lv_obj_set_style_shadow_width(label, 0, 0);
}

void style_plain_text(lv_obj_t* label, const lv_font_t* font)
{
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(label, LV_OPA_TRANSP, 0);
    lv_obj_set_style_radius(label, 0, 0);
    lv_obj_set_style_pad_all(label, 0, 0);
    lv_obj_set_style_shadow_width(label, 0, 0);
}

void style_fixed_text(lv_obj_t* label, const lv_font_t* font, lv_coord_t width)
{
    style_plain_text(label, font);
    lv_obj_set_width(label, width);
    lv_label_set_long_mode(label, LV_LABEL_LONG_CLIP);
}

lv_obj_t* make_line(lv_obj_t* parent, lv_coord_t width, uint32_t color)
{
    lv_obj_t* line = lv_line_create(parent);
    lv_obj_set_pos(line, 0, 0);
    lv_obj_set_size(line, 240, 240);
    lv_obj_set_style_border_width(line, 0, 0);
    lv_obj_set_style_outline_width(line, 0, 0);
    lv_obj_set_style_pad_all(line, 0, 0);
    lv_obj_set_style_line_width(line, width, 0);
    lv_obj_set_style_line_color(line, attitude_indicator_color(color), 0);
    lv_obj_set_style_line_opa(line, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_width(line, 0, 0);
    return line;
}

void update_attitude(const AttitudeIndicatorData& data)
{
    float pitch = fmaxf(-30.0f, fminf(30.0f, data.pitch_deg));
    float horizon_y = 120.0f - pitch * 2.0f;
    lv_obj_set_y(ground, (lv_coord_t)lroundf(horizon_y));
    lv_obj_set_style_transform_angle(ground, (lv_coord_t)lroundf(data.roll_deg * 10.0f), 0);

    float roll = data.roll_deg * (float)M_PI / 180.0f;
    float cos_roll = cosf(roll);
    float sin_roll = sinf(roll);

    float dx = 100.0f * cos_roll;
    float dy = 100.0f * sin_roll;
    horizon_points[0] = {clamp_coord(120.0f - dx), clamp_coord(horizon_y - dy)};
    horizon_points[1] = {clamp_coord(120.0f + dx), clamp_coord(horizon_y + dy)};
    lv_line_set_points(horizon, horizon_points, 2);

    const float ladder_offsets[5] = {-20.0f, -10.0f, 0.0f, 10.0f, 20.0f};
    const lv_coord_t ladder_half[5] = {22, 18, 32, 18, 22};
    for (int i = 0; i < 5; i++)
    {
        float ladder_pitch = ladder_offsets[i];
        float y = horizon_y - ladder_pitch * 2.0f;
        float half = ladder_half[i];
        float left_x = 120.0f - half * cos_roll - (horizon_y - y) * sin_roll;
        float left_y = y - (horizon_y - y) * cos_roll;
        float right_x = 120.0f + half * cos_roll - (horizon_y - y) * sin_roll;
        float right_y = y - (horizon_y - y) * cos_roll;
        ladder_points[i][0] = {clamp_coord(left_x), clamp_coord(left_y)};
        ladder_points[i][1] = {clamp_coord(right_x), clamp_coord(right_y)};
        lv_line_set_points(ladder[i], ladder_points[i], 2);
    }
}

void update_compass(const AttitudeIndicatorData& data)
{
    float heading = wrap_heading(data.heading_deg);
    for (int i = 0; i < 24; i++)
    {
        lv_obj_t* tick = ticks[i];
        if (i % 6 == 0)
        {
            lv_obj_add_flag(tick, LV_OBJ_FLAG_HIDDEN);
            continue;
        }
        lv_obj_clear_flag(tick, LV_OBJ_FLAG_HIDDEN);

        float angle = (i * 15.0f - heading) * (float)M_PI / 180.0f;
        float sin_angle = sinf(angle);
        float cos_angle = cosf(angle);
        tick_points[i][0] = {clamp_coord(120.0f + sin_angle * 98.0f), clamp_coord(120.0f - cos_angle * 98.0f)};
        tick_points[i][1] = {clamp_coord(120.0f + sin_angle * 108.0f), clamp_coord(120.0f - cos_angle * 108.0f)};
        lv_line_set_points(tick, tick_points[i], 2);
    }

    struct CardinalInfo { const char* text; float bearing; lv_obj_t* obj; };
    CardinalInfo cards[4] = {
        {"N", 0.0f, cardinals[0]}, {"E", 90.0f, cardinals[1]},
        {"S", 180.0f, cardinals[2]}, {"W", 270.0f, cardinals[3]}
    };
    for (int i = 0; i < 4; i++)
    {
        float relative = cards[i].bearing - heading;
        float angle = relative * (float)M_PI / 180.0f;
        lv_coord_t x = (lv_coord_t)lroundf(120.0f + sinf(angle) * 108.0f);
        lv_coord_t y = (lv_coord_t)lroundf(120.0f - cosf(angle) * 108.0f);
        lv_obj_set_pos(cards[i].obj, x - 8, y - 8);
    }

}

void update_telemetry(const AttitudeIndicatorData& data)
{
    int altitude_m = (int)lroundf(data.alt_m);
    if (altitude_m < 0) altitude_m = 0;
    if (altitude_m > 9999) altitude_m = 9999;
    char alt_text[5] = {};
    snprintf(alt_text, sizeof(alt_text), "%04d", altitude_m);
    int speed_mps = (int)lroundf(data.spd_mps);
    if (speed_mps < 0) speed_mps = 0;
    if (speed_mps > 999) speed_mps = 999;
    char spd_text[4] = {};
    snprintf(spd_text, sizeof(spd_text), "%03d", speed_mps);

    if (strcmp(alt_text, last_alt_text) != 0)
    {
        for (int i = 0; i < 4; i++)
        {
            char digit[2] = {alt_text[i], '\0'};
            lv_label_set_text(alt_digits[i], digit);
        }
        snprintf(last_alt_text, sizeof(last_alt_text), "%s", alt_text);
    }
    if (strcmp(spd_text, last_spd_text) != 0)
    {
        for (int i = 0; i < 3; i++)
        {
            char digit[2] = {spd_text[i], '\0'};
            lv_label_set_text(spd_digits[i], digit);
        }
        snprintf(last_spd_text, sizeof(last_spd_text), "%s", spd_text);
    }
}

void create_screen()
{
    attitude_indicator_screen = lv_obj_create(NULL);
    lv_obj_remove_style_all(attitude_indicator_screen);
    lv_obj_set_size(attitude_indicator_screen, 240, 240);
    lv_obj_set_pos(attitude_indicator_screen, 0, 0);
    lv_obj_set_style_border_width(attitude_indicator_screen, 0, 0);
    lv_obj_set_style_outline_width(attitude_indicator_screen, 0, 0);
    lv_obj_set_style_pad_all(attitude_indicator_screen, 0, 0);

    sky = lv_obj_create(attitude_indicator_screen);
    lv_obj_remove_style_all(sky);
    lv_obj_set_pos(sky, 0, 0);
    lv_obj_set_size(sky, 240, 240);
    lv_obj_set_style_border_width(sky, 0, 0);
    lv_obj_set_style_outline_width(sky, 0, 0);
    lv_obj_set_style_pad_all(sky, 0, 0);
    lv_obj_set_style_bg_color(sky, attitude_indicator_color(0x1A5699), 0);
    set_shadow_free(sky);

    ground = lv_obj_create(attitude_indicator_screen);
    lv_obj_remove_style_all(ground);
    lv_obj_set_pos(ground, -120, 120);
    lv_obj_set_size(ground, 480, 240);
    lv_obj_set_style_border_width(ground, 0, 0);
    lv_obj_set_style_outline_width(ground, 0, 0);
    lv_obj_set_style_pad_all(ground, 0, 0);
    lv_obj_set_style_bg_color(ground, attitude_indicator_color(0x6B3A18), 0);
    lv_obj_set_style_transform_pivot_x(ground, 240, 0);
    lv_obj_set_style_transform_pivot_y(ground, 0, 0);
    set_shadow_free(ground);

    horizon = make_line(attitude_indicator_screen, 2, 0xFFFFFF);

    for (int i = 0; i < 5; i++) ladder[i] = make_line(attitude_indicator_screen, 2, 0xFFFFFF);

    reticle_points[0][0] = {85, 120}; reticle_points[0][1] = {105, 120};
    reticle_points[1][0] = {105, 120}; reticle_points[1][1] = {120, 132};
    reticle_points[2][0] = {120, 132}; reticle_points[2][1] = {135, 120};
    reticle_points[3][0] = {135, 120}; reticle_points[3][1] = {155, 120};
    reticle_points[4][0] = {120, 132}; reticle_points[4][1] = {120, 140};
    for (int i = 0; i < 5; i++)
    {
        reticle[i] = make_line(attitude_indicator_screen, 3, 0x00FF55);
        lv_line_set_points(reticle[i], reticle_points[i], 2);
    }

    for (int i = 0; i < 24; i++)
    {
        ticks[i] = make_line(attitude_indicator_screen, 1, 0xFFFFFF);
    }

    const char* names[4] = {"N", "E", "S", "W"};
    for (int i = 0; i < 4; i++)
    {
        cardinals[i] = lv_label_create(attitude_indicator_screen);
        lv_obj_set_style_text_font(cardinals[i], &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(cardinals[i], i == 0 ? attitude_indicator_color(0xFF2222) : lv_color_white(), 0);
        lv_obj_set_style_shadow_width(cardinals[i], 0, 0);
        lv_label_set_text(cardinals[i], names[i]);
    }

    alt_label = lv_label_create(attitude_indicator_screen);
    style_plain_text(alt_label, &lv_font_montserrat_16);
    lv_label_set_text(alt_label, "ALT");
    lv_obj_set_pos(alt_label, 172, 104);
    for (int i = 0; i < 4; i++)
    {
        alt_digits[i] = lv_label_create(attitude_indicator_screen);
        style_fixed_text(alt_digits[i], &lv_font_montserrat_16, 12);
        lv_obj_set_pos(alt_digits[i], 158 + i * 12, 130);
        lv_obj_set_style_text_align(alt_digits[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_text(alt_digits[i], "0");
    }
    alt_unit = lv_label_create(attitude_indicator_screen);
    style_plain_text(alt_unit, &lv_font_montserrat_16);
    lv_obj_set_pos(alt_unit, 206, 130);
    lv_label_set_text(alt_unit, "m");

    spd_label = lv_label_create(attitude_indicator_screen);
    style_plain_text(spd_label, &lv_font_montserrat_16);
    lv_label_set_text(spd_label, "SPD");
    lv_obj_set_pos(spd_label, 12, 104);
    for (int i = 0; i < 3; i++)
    {
        spd_digits[i] = lv_label_create(attitude_indicator_screen);
        style_fixed_text(spd_digits[i], &lv_font_montserrat_16, 12);
        lv_obj_set_pos(spd_digits[i], 12 + i * 12, 130);
        lv_obj_set_style_text_align(spd_digits[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_text(spd_digits[i], "0");
    }
    spd_unit = lv_label_create(attitude_indicator_screen);
    style_plain_text(spd_unit, &lv_font_montserrat_16);
    lv_obj_set_pos(spd_unit, 48, 130);
    lv_label_set_text(spd_unit, "m/s");

    heartbeat_line = ui::createHeartbeatIndicator(attitude_indicator_screen);

    initialized = true;
}
}

void update_attitude_indicator(const AttitudeIndicatorData& data)
{
    if (!initialized) return;
    ui::updateHeartbeatIndicator(heartbeat_line, data.telemetry_connected, data.heartbeat_seq);
    AttitudeIndicatorData safe = data;
    if (!isfinite(safe.roll_deg)) safe.roll_deg = 0.0f;
    if (!isfinite(safe.pitch_deg)) safe.pitch_deg = 0.0f;
    if (!isfinite(safe.heading_deg)) safe.heading_deg = 0.0f;
    if (!isfinite(safe.alt_m)) safe.alt_m = 0.0f;
    if (!isfinite(safe.spd_mps)) safe.spd_mps = 0.0f;
    uint32_t now = millis();
    if (now - last_update_ms < 50) return;

    if (have_last_data)
    {
        float dh = fabsf(wrap_heading(safe.heading_deg) - wrap_heading(last_data.heading_deg));
        if (dh > 180.0f) dh = 360.0f - dh;
        bool attitude_changed = fabsf(safe.roll_deg - last_data.roll_deg) >= 0.5f ||
                                fabsf(safe.pitch_deg - last_data.pitch_deg) >= 0.5f;
        bool compass_changed = dh >= 1.0f;
        if (!attitude_changed && !compass_changed)
        {
            char alt[16], spd[16];
            int altitude_m = (int)lroundf(safe.alt_m);
            if (altitude_m < 0) altitude_m = 0;
            if (altitude_m > 9999) altitude_m = 9999;
            snprintf(alt, sizeof(alt), "%04d", altitude_m);
            int speed_mps = (int)lroundf(safe.spd_mps);
            if (speed_mps < 0) speed_mps = 0;
            if (speed_mps > 999) speed_mps = 999;
            snprintf(spd, sizeof(spd), "%03d", speed_mps);
            if (strcmp(alt, last_alt_text) == 0 && strcmp(spd, last_spd_text) == 0)
                return;
        }
        if (attitude_changed) update_attitude(safe);
        if (compass_changed) update_compass(safe);
        update_telemetry(safe);
    }
    else
    {
        update_attitude(safe);
        update_compass(safe);
        update_telemetry(safe);
    }

    last_update_ms = now;
    last_data = safe;
    have_last_data = true;
}

namespace lvgl_attitude_indicator
{
void init()
{
    create_screen();
}

void show()
{
    if (!attitude_indicator_screen) return;
    lv_obj_clear_flag(attitude_indicator_screen, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_bg_color(attitude_indicator_screen, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(attitude_indicator_screen, LV_OPA_COVER, 0);
    lv_obj_invalidate(attitude_indicator_screen);
    lv_scr_load(attitude_indicator_screen);
}

void hide()
{
    /* ScreenManager performs the next immediate load. Do not cross-load here. */
}

void update(const AttitudeIndicatorData& data)
{
    update_attitude_indicator(data);
}

void set_mock_enabled(bool enabled)
{
    mock_enabled = enabled;
}

void update_mock()
{
    if (!mock_enabled) return;
    uint32_t ms = millis();
    mock_data.roll_deg = 18.0f * sinf(ms / 1800.0f);
    mock_data.pitch_deg = 8.0f * sinf(ms / 2600.0f);
    mock_data.heading_deg = fmodf(ms / 100.0f, 360.0f);
    mock_data.alt_m = 120.0f + 5.0f * sinf(ms / 2200.0f);
    mock_data.spd_mps = 14.0f + 2.0f * sinf(ms / 1600.0f);
    update_attitude_indicator(mock_data);
}
}
