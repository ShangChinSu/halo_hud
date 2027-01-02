#include "ui/LvglDashboard.h"
#include "ui/speed_base_image.h"
#include "ui/AttitudeIndicator.h"
#include "ui/HeartbeatIndicator.h"

#include <lvgl.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#ifdef HEADLESS_UI
#include <stdlib.h>
#else
#include <esp_heap_caps.h>
#endif

namespace
{
Arduino_GFX* display_gfx = nullptr;
lv_disp_draw_buf_t draw_buf;
lv_disp_drv_t display_driver;
lv_color_t* buf1 = nullptr;
lv_color_t* buf2 = nullptr;
constexpr uint32_t HEADLESS_WIDTH = 240;
constexpr uint32_t HEADLESS_HEIGHT = 240;
uint16_t headless_framebuffer[HEADLESS_WIDTH * HEADLESS_HEIGHT] = {};

lv_obj_t* dashboard_screen = nullptr;
lv_obj_t* base_image = nullptr;
lv_obj_t* mask_obj = nullptr;
lv_obj_t* arc = nullptr;
lv_obj_t* speed_digits[5] = {};
lv_obj_t* unit_label = nullptr;
lv_obj_t* fix_label = nullptr;
lv_obj_t* avg_label = nullptr;
lv_obj_t* time_label = nullptr;
lv_obj_t* target_prefix_label = nullptr;
lv_obj_t* target_digits[4] = {};
lv_obj_t* target_unit_label = nullptr;
lv_obj_t* wp_prefix_label = nullptr;
lv_obj_t* wp_digits[2] = {};
lv_obj_t* heartbeat_line = nullptr;

SpeedUiConfig ui_config;
bool initialized = false;
float last_speed = NAN;
uint32_t last_fix_type = UINT32_MAX;
int16_t mask_rendered_height = -1;
DashboardMode dashboard_mode =
#if HALO_HUD_MODE == HALO_MODE_DRONE
    DashboardMode::UAV;
#else
    DashboardMode::Bike;
#endif

void flush_display(lv_disp_drv_t* drv, const lv_area_t* area, lv_color_t* color_p)
{
#ifdef HEADLESS_UI
    int32_t x1 = area->x1 < 0 ? 0 : area->x1;
    int32_t y1 = area->y1 < 0 ? 0 : area->y1;
    int32_t x2 = area->x2 >= HEADLESS_WIDTH ? HEADLESS_WIDTH - 1 : area->x2;
    int32_t y2 = area->y2 >= HEADLESS_HEIGHT ? HEADLESS_HEIGHT - 1 : area->y2;
    int32_t width = x2 - x1 + 1;
    for (int32_t y = y1; y <= y2; y++)
    {
        for (int32_t x = x1; x <= x2; x++)
        {
            headless_framebuffer[y * HEADLESS_WIDTH + x] =
                color_p[(y - y1) * width + (x - x1)].full;
        }
    }
#else
    if (display_gfx)
    {
        int32_t x1 = area->x1 < 0 ? 0 : area->x1;
        int32_t y1 = area->y1 < 0 ? 0 : area->y1;
        int32_t x2 = area->x2 > 239 ? 239 : area->x2;
        int32_t y2 = area->y2 > 239 ? 239 : area->y2;
        int32_t width = x2 - x1 + 1;
        int32_t height = y2 - y1 + 1;
        if (width <= 0 || height <= 0)
        {
            lv_disp_flush_ready(drv);
            return;
        }
        display_gfx->draw16bitRGBBitmap(x1, y1,
                                        reinterpret_cast<uint16_t*>(color_p),
                                        width, height);
    }
    /* Arduino_GFX's synchronous 16-bit bitmap path has completed before return.
       It is therefore safe to release this LVGL draw buffer. */
#endif
    lv_disp_flush_ready(drv);
}

void set_arc_color(lv_color_t color)
{
    lv_obj_set_style_arc_color(arc, color, LV_PART_INDICATOR);
}

lv_color_t lerp_rgb(uint8_t r0, uint8_t g0, uint8_t b0,
                    uint8_t r1, uint8_t g1, uint8_t b1, float t)
{
    t = constrain(t, 0.0f, 1.0f);
    return lv_color_make((uint8_t)(r0 + (r1 - r0) * t),
                         (uint8_t)(g0 + (g1 - g0) * t),
                         (uint8_t)(b0 + (b1 - b0) * t));
}

const char* fix_text(uint32_t fix_type)
{
    if (fix_type >= 3) return "3D FIX";
    if (fix_type == 2) return "2D FIX";
    if (fix_type == 1) return "FIX";
    return "NO FIX";
}

lv_color_t fix_color(uint32_t fix_type)
{
    if (fix_type >= 3) return lv_color_hex(0x20FF7A);
    if (fix_type == 2) return lv_color_hex(0x55AAFF);
    if (fix_type == 1) return lv_color_hex(0xFFB020);
    return lv_color_hex(0xFF5555);
}
}

namespace lvgl_dashboard
{

void init(Arduino_GFX* gfx)
{
    display_gfx = gfx;
    lv_init();

#ifdef HEADLESS_UI
    buf1 = static_cast<lv_color_t*>(malloc(240 * 40 * sizeof(lv_color_t)));
    buf2 = static_cast<lv_color_t*>(malloc(240 * 40 * sizeof(lv_color_t)));
#else
    buf1 = static_cast<lv_color_t*>(heap_caps_malloc(240 * 40 * sizeof(lv_color_t),
                                                     MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
    buf2 = static_cast<lv_color_t*>(heap_caps_malloc(240 * 40 * sizeof(lv_color_t),
                                                     MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL));
#endif
    if (buf1 == nullptr || buf2 == nullptr)
    {
        Serial.println("[LVGL] DMA draw buffer allocation failed!");
        return;
    }
    lv_disp_draw_buf_init(&draw_buf, buf1, buf2, 240 * 40);
    lv_disp_drv_init(&display_driver);
    display_driver.hor_res = 240;
    display_driver.ver_res = 240;
    display_driver.draw_buf = &draw_buf;
    display_driver.flush_cb = flush_display;
    lv_disp_drv_register(&display_driver);

    dashboard_screen = lv_obj_create(NULL);
    lv_obj_remove_style_all(dashboard_screen);
    lv_obj_set_size(dashboard_screen, 240, 240);
    lv_obj_set_style_bg_color(dashboard_screen, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(dashboard_screen, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(dashboard_screen, 0, 0);
    lv_obj_set_style_outline_width(dashboard_screen, 0, 0);
    lv_obj_set_style_pad_all(dashboard_screen, 0, 0);

    base_image = lv_img_create(dashboard_screen);
    lv_img_set_src(base_image, &speed_base_image);
    lv_obj_clear_flag(base_image, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_pos(base_image, 0, 0);

    mask_obj = lv_obj_create(dashboard_screen);
    lv_obj_remove_style_all(mask_obj);
    lv_obj_set_size(mask_obj, 240, 240);
    lv_obj_set_align(mask_obj, LV_ALIGN_TOP_MID);
    lv_obj_set_style_bg_color(mask_obj, lv_color_hex(0x000000), 0);
    lv_obj_set_style_bg_opa(mask_obj, LV_OPA_COVER, 0);
    lv_obj_set_height(mask_obj, 0);
    mask_rendered_height = 0;

    arc = lv_arc_create(dashboard_screen);
    lv_obj_set_size(arc, 224, 224);
    lv_obj_center(arc);
    lv_arc_set_bg_angles(arc, 150, 30);
    lv_arc_set_rotation(arc, 0);
    lv_arc_set_range(arc, 0, 100);
    lv_arc_set_mode(arc, LV_ARC_MODE_NORMAL);
    lv_obj_set_style_arc_width(arc, 8, LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc, 8, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc, lv_color_hex(0x334455), LV_PART_MAIN);

    fix_label = lv_label_create(dashboard_screen);
    lv_obj_set_style_text_font(fix_label, &lv_font_montserrat_20, 0);
    lv_obj_set_width(fix_label, 96);
    lv_obj_set_style_text_align(fix_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_ver(fix_label, 3, 0);
    lv_obj_set_style_shadow_width(fix_label, 0, 0);
    lv_obj_set_style_border_width(fix_label, 2, 0);
    lv_obj_set_style_radius(fix_label, 6, 0);
    lv_obj_set_style_text_color(fix_label, lv_color_hex(0x20FF7A), 0);
    lv_obj_set_style_border_color(fix_label, lv_color_hex(0x20FF7A), 0);
    lv_obj_set_style_bg_color(fix_label, lv_color_hex(0x20FF7A), 0);
    lv_obj_set_style_bg_opa(fix_label, LV_OPA_20, 0);
    lv_obj_align(fix_label, LV_ALIGN_TOP_MID, 0, 32);
    lv_label_set_text(fix_label, "NO FIX");

    heartbeat_line = ui::createHeartbeatIndicator(dashboard_screen);

    for (lv_coord_t i = 0; i < 5; i++)
    {
        speed_digits[i] = lv_label_create(dashboard_screen);
        lv_obj_set_style_text_font(speed_digits[i], &lv_font_montserrat_48, 0);
        lv_obj_set_style_text_color(speed_digits[i], lv_color_white(), 0);
        lv_obj_set_width(speed_digits[i], 36);
        lv_obj_set_height(speed_digits[i], 58);
        lv_obj_set_style_text_align(speed_digits[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(speed_digits[i], 0, 0);
        lv_obj_set_style_shadow_width(speed_digits[i], 0, 0);
        lv_label_set_long_mode(speed_digits[i], LV_LABEL_LONG_CLIP);
        lv_obj_set_pos(speed_digits[i], 30 + i * 36, 92);
        lv_label_set_text(speed_digits[i], "");
    }

    unit_label = lv_label_create(dashboard_screen);
    lv_obj_set_style_text_font(unit_label, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(unit_label, lv_color_white(), 0);
    lv_obj_set_style_text_letter_space(unit_label, 2, 0);
    lv_label_set_text(unit_label, "KM/H");
    lv_obj_align(unit_label, LV_ALIGN_CENTER, 0, 34);

    avg_label = lv_label_create(dashboard_screen);
    lv_obj_set_style_text_font(avg_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(avg_label, lv_color_white(), 0);
    lv_obj_set_width(avg_label, 210);
    lv_obj_set_style_text_align(avg_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(avg_label, LV_ALIGN_BOTTOM_MID, 0, -38);

    time_label = lv_label_create(dashboard_screen);
    lv_obj_set_style_text_font(time_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(time_label, lv_color_white(), 0);
    lv_obj_set_width(time_label, 210);
    lv_obj_set_style_text_align(time_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(time_label, LV_ALIGN_BOTTOM_MID, 0, -18);

    target_prefix_label = lv_label_create(dashboard_screen);
    lv_obj_set_style_text_font(target_prefix_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(target_prefix_label, lv_color_white(), 0);
    lv_obj_set_size(target_prefix_label, 64, 18);
    lv_obj_set_style_text_align(target_prefix_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_all(target_prefix_label, 0, 0);
    lv_obj_set_style_shadow_width(target_prefix_label, 0, 0);
    lv_label_set_long_mode(target_prefix_label, LV_LABEL_LONG_CLIP);
    lv_obj_set_pos(target_prefix_label, 64, 184);
    lv_label_set_text(target_prefix_label, "TARGET");

    for (lv_coord_t i = 0; i < 4; i++)
    {
        target_digits[i] = lv_label_create(dashboard_screen);
        lv_obj_set_style_text_font(target_digits[i], &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(target_digits[i], lv_color_white(), 0);
        lv_obj_set_size(target_digits[i], 10, 18);
        lv_obj_set_style_text_align(target_digits[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(target_digits[i], 0, 0);
        lv_obj_set_style_shadow_width(target_digits[i], 0, 0);
        lv_label_set_long_mode(target_digits[i], LV_LABEL_LONG_CLIP);
        lv_obj_set_pos(target_digits[i], 128 + i * 10, 184);
    }

    target_unit_label = lv_label_create(dashboard_screen);
    lv_obj_set_style_text_font(target_unit_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(target_unit_label, lv_color_white(), 0);
    lv_obj_set_width(target_unit_label, 24);
    lv_obj_set_style_text_align(target_unit_label, LV_TEXT_ALIGN_LEFT, 0);
    lv_obj_set_style_pad_all(target_unit_label, 0, 0);
    lv_obj_set_style_shadow_width(target_unit_label, 0, 0);
    lv_obj_set_pos(target_unit_label, 170, 184);

    wp_prefix_label = lv_label_create(dashboard_screen);
    lv_obj_set_style_text_font(wp_prefix_label, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(wp_prefix_label, lv_color_white(), 0);
    lv_obj_set_size(wp_prefix_label, 32, 18);
    lv_obj_set_style_text_align(wp_prefix_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_all(wp_prefix_label, 0, 0);
    lv_obj_set_style_shadow_width(wp_prefix_label, 0, 0);
    lv_label_set_long_mode(wp_prefix_label, LV_LABEL_LONG_CLIP);
    lv_obj_set_pos(wp_prefix_label, 94, 204);
    lv_label_set_text(wp_prefix_label, "WP");

    for (lv_coord_t i = 0; i < 2; i++)
    {
        wp_digits[i] = lv_label_create(dashboard_screen);
        lv_obj_set_style_text_font(wp_digits[i], &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(wp_digits[i], lv_color_white(), 0);
        lv_obj_set_size(wp_digits[i], 10, 18);
        lv_obj_set_style_text_align(wp_digits[i], LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_style_pad_all(wp_digits[i], 0, 0);
        lv_obj_set_style_shadow_width(wp_digits[i], 0, 0);
        lv_label_set_long_mode(wp_digits[i], LV_LABEL_LONG_CLIP);
        lv_obj_set_pos(wp_digits[i], 126 + i * 10, 204);
    }

    lvgl_attitude_indicator::init();
    lv_scr_load(dashboard_screen);
    initialized = true;
}

void show()
{
    if (!dashboard_screen) return;
    lv_obj_clear_flag(dashboard_screen, LV_OBJ_FLAG_HIDDEN);
    lv_obj_set_style_bg_color(dashboard_screen, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(dashboard_screen, LV_OPA_COVER, 0);
    lv_obj_clear_flag(base_image, LV_OBJ_FLAG_HIDDEN);
    int target_mask = 0;
    if (!isnan(last_speed))
    {
        float arc_max = ui_config.arc_max_speed > 0.0f ? ui_config.arc_max_speed : 1.0f;
        float reveal = constrain(last_speed / arc_max, 0.0f, 1.0f);
        target_mask = (int)lroundf((1.0f - reveal) * 240.0f);
    }
    lv_obj_set_height(mask_obj, target_mask);
    mask_rendered_height = target_mask;
    lv_obj_invalidate(dashboard_screen);
    lv_obj_invalidate(base_image);
    lv_scr_load(dashboard_screen);
}

void hide()
{
    /* ScreenManager loads the next screen immediately; do not hide/clear the
       previous screen object or LVGL may expose an unpainted default layer. */
}

void update(const VehicleMetrics& metrics)
{
    if (!initialized) return;

    lv_obj_align(fix_label, LV_ALIGN_TOP_MID, 0, 32);
    ui::updateHeartbeatIndicator(heartbeat_line, metrics.telemetry_connected, metrics.heartbeat_seq);

    if (last_fix_type != metrics.gnss.fix_type)
    {
        lv_label_set_text(fix_label, fix_text(metrics.gnss.fix_type));
        lv_color_t state_color = fix_color(metrics.gnss.fix_type);
        lv_obj_set_style_text_color(fix_label, state_color, 0);
        lv_obj_set_style_border_color(fix_label, state_color, 0);
        lv_obj_set_style_bg_color(fix_label, state_color, 0);
        lv_obj_set_style_bg_opa(fix_label, LV_OPA_20, 0);
        last_fix_type = metrics.gnss.fix_type;
    }

    float speed = fmaxf(0.0f, metrics.speed_mps * 3.6f);
    float arc_max = ui_config.arc_max_speed > 0.0f ? ui_config.arc_max_speed : 1.0f;
    float reveal = constrain(speed / arc_max, 0.0f, 1.0f);
    int target_mask = (int)lroundf((1.0f - reveal) * 240.0f);
    if (target_mask <= 0 || target_mask >= 240 ||
        mask_rendered_height < 0 || abs(target_mask - mask_rendered_height) >= 2)
    {
        lv_obj_set_height(mask_obj, target_mask);
        mask_rendered_height = target_mask;
    }

    if (isnan(last_speed) || fabsf(speed - last_speed) >= 0.05f)
    {
        char speed_text[16];
        snprintf(speed_text, sizeof(speed_text), "%04.1f", speed);
        lv_coord_t char_count = (lv_coord_t)strlen(speed_text);
        lv_coord_t group_start_x = 120 - (char_count * 36) / 2;
        for (lv_coord_t i = 0; i < 5; i++)
        {
            if (i < char_count)
            {
                char digit[2] = {speed_text[i], '\0'};
                lv_obj_set_pos(speed_digits[i], group_start_x + i * 36, 92);
                lv_label_set_text(speed_digits[i], digit);
            }
            else
            {
                lv_obj_set_pos(speed_digits[i], 0, 240);
                lv_label_set_text(speed_digits[i], "");
            }
        }
        last_speed = speed;
    }

    char primary_text[32];
    char secondary_text[32];
    if (dashboard_mode == DashboardMode::Bike)
    {
        snprintf(primary_text, sizeof(primary_text), "AVG %.1f", metrics.avg_speed_mps * 3.6f);
        snprintf(secondary_text, sizeof(secondary_text), "DIST %.2f km", metrics.trip_distance_km);
        lv_obj_clear_flag(avg_label, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(time_label, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(target_prefix_label, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(target_unit_label, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(wp_prefix_label, LV_OBJ_FLAG_HIDDEN);
        for (lv_coord_t i = 0; i < 4; i++)
            lv_obj_add_flag(target_digits[i], LV_OBJ_FLAG_HIDDEN);
        for (lv_coord_t i = 0; i < 2; i++)
            lv_obj_add_flag(wp_digits[i], LV_OBJ_FLAG_HIDDEN);
    }
    else
    {
        lv_obj_add_flag(avg_label, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(time_label, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(target_prefix_label, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(target_unit_label, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(wp_prefix_label, LV_OBJ_FLAG_HIDDEN);

        char target_text[5] = "----";
        if (!metrics.has_navigation)
        {
            snprintf(target_text, sizeof(target_text), "----");
            lv_label_set_text(target_unit_label, "--");
        }
        else if (metrics.distance_to_target_m >= 1000.0f)
        {
            float target_km = metrics.distance_to_target_m / 1000.0f;
            if (target_km > 999.9f) target_km = 999.9f;
            snprintf(target_text, sizeof(target_text), "%04.1f", target_km);
            lv_label_set_text(target_unit_label, "km");
        }
        else
        {
            int target_m = (int)lroundf(metrics.distance_to_target_m);
            if (target_m < 0) target_m = 0;
            if (target_m > 9999) target_m = 9999;
            snprintf(target_text, sizeof(target_text), "%04d", target_m);
            lv_label_set_text(target_unit_label, "m");
        }
        lv_coord_t target_count = (lv_coord_t)strlen(target_text);
        for (lv_coord_t i = 0; i < 4; i++)
        {
            lv_obj_clear_flag(target_digits[i], LV_OBJ_FLAG_HIDDEN);
            char digit[2] = {i < target_count ? target_text[i] : ' ', '\0'};
            lv_label_set_text(target_digits[i], digit);
        }

        char wp_text[3] = "--";
        if (metrics.has_navigation)
        {
            uint32_t waypoints = metrics.remaining_waypoints;
            if (waypoints > 99) waypoints = 99;
            snprintf(wp_text, sizeof(wp_text), "%02lu", (unsigned long)waypoints);
        }
        for (lv_coord_t i = 0; i < 2; i++)
        {
            lv_obj_clear_flag(wp_digits[i], LV_OBJ_FLAG_HIDDEN);
            char digit[2] = {wp_text[i], '\0'};
            lv_label_set_text(wp_digits[i], digit);
        }
        snprintf(primary_text, sizeof(primary_text), "");
        snprintf(secondary_text, sizeof(secondary_text), "");
    }
    lv_label_set_text(avg_label, primary_text);
    lv_label_set_text(time_label, secondary_text);

    int arc_value = (int)roundf(fminf(speed / arc_max, 1.0f) * 100.0f);
    lv_arc_set_value(arc, arc_value);

    if (speed < ui_config.speed_mid)
    {
        float t = ui_config.speed_mid > 0.0f ? speed / ui_config.speed_mid : 1.0f;
        set_arc_color(lerp_rgb(66, 221, 255, 102, 221, 255, t));
    }
    else if (speed < ui_config.speed_high)
    {
        float span = ui_config.speed_high - ui_config.speed_mid;
        float t = span > 0.0f ? (speed - ui_config.speed_mid) / span : 1.0f;
        set_arc_color(lerp_rgb(102, 221, 255, 124, 255, 0, t));
    }
    else
    {
        float span = arc_max - ui_config.speed_high;
        float t = span > 0.0f ? (speed - ui_config.speed_high) / span : 1.0f;
        set_arc_color(lerp_rgb(124, 255, 0, 255, 85, 0, t));
    }
}

SpeedUiConfig& config()
{
    return ui_config;
}

void setMode(DashboardMode mode)
{
    dashboard_mode = mode;
    last_speed = NAN;
}

DashboardMode mode()
{
    return dashboard_mode;
}

#ifdef HEADLESS_UI
const uint16_t* headlessFramebuffer()
{
    return headless_framebuffer;
}
#endif

}
