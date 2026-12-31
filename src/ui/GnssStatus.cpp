#include "ui/GnssStatus.h"

#include <lvgl.h>
#include <math.h>
#include <stdio.h>

namespace
{
lv_obj_t* screen = nullptr;
lv_obj_t* fix_label = nullptr;
lv_obj_t* satellites_label = nullptr;
lv_obj_t* lat_value = nullptr;
lv_obj_t* lon_value = nullptr;
lv_obj_t* alt_value = nullptr;
lv_obj_t* hdop_label = nullptr;
lv_obj_t* speed_label = nullptr;
lv_obj_t* ticks[72] = {};
lv_obj_t* cardinals[4] = {};
lv_point_t tick_points[72][2];
bool initialized = false;
GnssStatusUiConfig ui_config;

lv_obj_t* make_line(lv_coord_t width, uint32_t color)
{
    lv_obj_t* line = lv_line_create(screen);
    lv_obj_set_pos(line, 0, 0);
    lv_obj_set_size(line, 240, 240);
    lv_obj_set_style_border_width(line, 0, 0);
    lv_obj_set_style_outline_width(line, 0, 0);
    lv_obj_set_style_pad_all(line, 0, 0);
    lv_obj_set_style_line_width(line, width, 0);
    lv_obj_set_style_line_color(line, lv_color_hex(color), 0);
    lv_obj_set_style_line_opa(line, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_width(line, 0, 0);
    return line;
}

lv_obj_t* make_label(lv_coord_t x, lv_coord_t y, const lv_font_t* font,
                     uint32_t color, lv_text_align_t align)
{
    lv_obj_t* label = lv_label_create(screen);
    lv_obj_set_pos(label, x, y);
    lv_obj_set_width(label, 240);
    lv_obj_set_style_text_align(label, align, 0);
    lv_obj_set_style_text_font(label, font, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(color), 0);
    lv_obj_set_style_shadow_width(label, 0, 0);
    return label;
}

lv_obj_t* make_arc(lv_coord_t size)
{
    lv_obj_t* arc = lv_arc_create(screen);
    lv_obj_set_size(arc, size, size);
    lv_obj_center(arc);
    lv_arc_set_bg_angles(arc, 0, 360);
    lv_arc_set_range(arc, 0, 360);
    lv_arc_set_value(arc, 0);
    lv_obj_set_style_arc_width(arc, 1, LV_PART_MAIN);
    lv_obj_set_style_arc_width(arc, 1, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(arc, lv_color_hex(0x6A7888), LV_PART_MAIN);
    lv_obj_set_style_arc_color(arc, lv_color_hex(0x6A7888), LV_PART_INDICATOR);
    lv_obj_set_style_arc_opa(arc, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_arc_opa(arc, LV_OPA_TRANSP, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(arc, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(arc, 0, 0);
    lv_obj_set_style_outline_width(arc, 0, 0);
    lv_obj_set_style_pad_all(arc, 0, 0);
    lv_obj_remove_style(arc, nullptr, LV_PART_KNOB);
    return arc;
}

void create_screen()
{
    if (screen) return;

    screen = lv_obj_create(nullptr);
    lv_obj_remove_style_all(screen);
    lv_obj_set_size(screen, 240, 240);
    lv_obj_set_style_bg_color(screen, lv_color_black(), 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);

    make_arc(218);
    make_arc(184);
    make_arc(150);

    for (int i = 0; i < 72; i++)
    {
        float angle = i * 360.0f / 72.0f * (float)M_PI / 180.0f;
        float outer = 116.0f;
        float inner = (i % 6 == 0) ? 106.0f : 112.0f;
        tick_points[i][0] = {(lv_coord_t)lroundf(120.0f + sinf(angle) * inner),
                             (lv_coord_t)lroundf(120.0f - cosf(angle) * inner)};
        tick_points[i][1] = {(lv_coord_t)lroundf(120.0f + sinf(angle) * outer),
                             (lv_coord_t)lroundf(120.0f - cosf(angle) * outer)};
        ticks[i] = make_line((i % 6 == 0) ? 2 : 1, 0x59646A);
        lv_line_set_points(ticks[i], tick_points[i], 2);
        if (i % 18 == 0)
        {
            lv_obj_add_flag(ticks[i], LV_OBJ_FLAG_HIDDEN);
        }
    }

    const char* cardinal_names[4] = {"N", "E", "S", "W"};
    for (int i = 0; i < 4; i++)
    {
        cardinals[i] = make_label(112, 112, &lv_font_montserrat_16,
                                  i == 0 ? 0xFF2222 : 0x9AA0A6, LV_TEXT_ALIGN_CENTER);
        lv_obj_set_width(cardinals[i], 16);
        lv_label_set_text(cardinals[i], cardinal_names[i]);
    }

    fix_label = make_label(72, 42, &lv_font_montserrat_20, 0x20FF7A, LV_TEXT_ALIGN_CENTER);
    lv_obj_set_width(fix_label, 96);
    lv_obj_set_style_bg_color(fix_label, lv_color_hex(0x003A1D), 0);
    lv_obj_set_style_bg_opa(fix_label, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(fix_label, lv_color_hex(0x20FF7A), 0);
    lv_obj_set_style_border_width(fix_label, 2, 0);
    lv_obj_set_style_radius(fix_label, 6, 0);
    lv_obj_set_style_pad_ver(fix_label, 3, 0);

    satellites_label = make_label(0, 74, &lv_font_montserrat_20, 0xBFC9C4, LV_TEXT_ALIGN_CENTER);

    lat_value = make_label(0, 102, &lv_font_montserrat_16, 0xFFFFFF, LV_TEXT_ALIGN_CENTER);
    lon_value = make_label(0, 127, &lv_font_montserrat_16, 0xFFFFFF, LV_TEXT_ALIGN_CENTER);
    alt_value = make_label(0, 152, &lv_font_montserrat_16, 0x20FF7A, LV_TEXT_ALIGN_CENTER);

    hdop_label = make_label(0, 178, &lv_font_montserrat_14, 0xD4D8DF, LV_TEXT_ALIGN_CENTER);
    speed_label = make_label(0, 198, &lv_font_montserrat_14, 0xD4D8DF, LV_TEXT_ALIGN_CENTER);

    initialized = true;
}

void update_compass(float heading_deg)
{
    while (heading_deg < 0.0f) heading_deg += 360.0f;
    while (heading_deg >= 360.0f) heading_deg -= 360.0f;

    for (int i = 0; i < 72; i++)
    {
        float bearing = i * 5.0f - heading_deg;
        float angle = bearing * (float)M_PI / 180.0f;
        float outer = 116.0f;
        float inner = (i % 6 == 0) ? 106.0f : 112.0f;
        tick_points[i][0] = {(lv_coord_t)lroundf(120.0f + sinf(angle) * inner),
                             (lv_coord_t)lroundf(120.0f - cosf(angle) * inner)};
        tick_points[i][1] = {(lv_coord_t)lroundf(120.0f + sinf(angle) * outer),
                             (lv_coord_t)lroundf(120.0f - cosf(angle) * outer)};
        lv_line_set_points(ticks[i], tick_points[i], 2);
        if (i % 18 == 0)
        {
            lv_obj_add_flag(ticks[i], LV_OBJ_FLAG_HIDDEN);
        }
        else
        {
            lv_obj_clear_flag(ticks[i], LV_OBJ_FLAG_HIDDEN);
        }
    }

    const float bearings[4] = {0.0f, 90.0f, 180.0f, 270.0f};
    for (int i = 0; i < 4; i++)
    {
        float relative = bearings[i] - heading_deg;
        float angle = relative * (float)M_PI / 180.0f;
        lv_coord_t x = (lv_coord_t)lroundf(120.0f + sinf(angle) * 108.0f - 8.0f);
        lv_coord_t y = (lv_coord_t)lroundf(120.0f - cosf(angle) * 108.0f - 8.0f);
        lv_obj_set_pos(cardinals[i], x, y);
    }
}

const char* fix_text(uint32_t fix_type)
{
    if (fix_type >= 3) return "3D FIX";
    if (fix_type == 2) return "2D FIX";
    if (fix_type == 1) return "FIX";
    return "NO FIX";
}

uint32_t fix_color(uint32_t fix_type)
{
    if (fix_type >= 3) return ui_config.fix_3d_color;
    if (fix_type == 2) return ui_config.fix_2d_color;
    if (fix_type == 1) return ui_config.fix_color;
    return ui_config.no_fix_color;
}
}

namespace lvgl_gnss_status
{
void init()
{
    create_screen();
}

void show()
{
    if (!screen) init();
    if (!screen) return;
    lv_scr_load(screen);
}

void hide()
{
}

void update(const GnssStatusData& data)
{
    if (!screen) init();
    if (!screen) return;

    char text[48];
    update_compass(data.has_heading ? data.heading_deg : 0.0f);
    lv_label_set_text(fix_label, fix_text(data.fix_type));
    uint32_t state_color = fix_color(data.fix_type);
    lv_obj_set_style_text_color(fix_label, lv_color_hex(state_color), 0);
    lv_obj_set_style_border_color(fix_label, lv_color_hex(state_color), 0);
    lv_obj_set_style_bg_color(fix_label, lv_color_hex(state_color), 0);
    lv_obj_set_style_bg_opa(fix_label, LV_OPA_20, 0);
    snprintf(text, sizeof(text), "SAT %lu", (unsigned long)data.satellites);
    lv_label_set_text(satellites_label, text);
    snprintf(text, sizeof(text), "LAT %.6f", data.lat_deg);
    lv_label_set_text(lat_value, text);
    snprintf(text, sizeof(text), "LON %.6f", data.lon_deg);
    lv_label_set_text(lon_value, text);
    snprintf(text, sizeof(text), "ALT %.1f m", data.alt_m);
    lv_label_set_text(alt_value, text);

    if (data.has_hdop)
        snprintf(text, sizeof(text), "HDOP %.2f", data.hdop);
    else
        snprintf(text, sizeof(text), "HDOP --");
    lv_label_set_text(hdop_label, text);
    if (data.has_speed)
    {
        snprintf(text, sizeof(text), "SPEED %.1f km/h", data.speed_mps * 3.6f);
    }
    else
    {
        snprintf(text, sizeof(text), "SPEED --");
    }
    lv_label_set_text(speed_label, text);
}

GnssStatusUiConfig& config()
{
    return ui_config;
}
}
