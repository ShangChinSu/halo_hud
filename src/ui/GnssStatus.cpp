#include "ui/GnssStatus.h"
#include "ui/HeartbeatIndicator.h"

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
lv_obj_t* satellite_digits[2] = {};
lv_obj_t* lat_digits[10] = {};
lv_obj_t* lon_digits[11] = {};
lv_obj_t* alt_digits[6] = {};
lv_obj_t* hdop_digits[5] = {};
lv_obj_t* speed_digits[5] = {};
lv_obj_t* alt_unit = nullptr;
lv_obj_t* speed_unit = nullptr;
lv_obj_t* ticks[72] = {};
lv_obj_t* cardinals[4] = {};
lv_obj_t* heartbeat_line = nullptr;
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

lv_obj_t* make_digit(lv_coord_t x, lv_coord_t y, const lv_font_t* font,
                     uint32_t color)
{
    lv_obj_t* digit = lv_label_create(screen);
    lv_obj_set_pos(digit, x, y);
    lv_obj_set_width(digit, 12);
    lv_obj_set_style_text_align(digit, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(digit, font, 0);
    lv_obj_set_style_text_color(digit, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(digit, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(digit, 0, 0);
    lv_obj_set_style_pad_all(digit, 0, 0);
    lv_obj_set_style_shadow_width(digit, 0, 0);
    lv_label_set_long_mode(digit, LV_LABEL_LONG_CLIP);
    lv_label_set_text(digit, "0");
    return digit;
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

    heartbeat_line = ui::createHeartbeatIndicator(screen);

    satellites_label = make_label(84, 74, &lv_font_montserrat_20, 0xBFC9C4, LV_TEXT_ALIGN_RIGHT);
    lv_obj_set_width(satellites_label, 38);
    lv_label_set_long_mode(satellites_label, LV_LABEL_LONG_CLIP);
    lv_label_set_text(satellites_label, "SAT");
    for (int i = 0; i < 2; i++)
        satellite_digits[i] = make_digit(126 + i * 12, 74, &lv_font_montserrat_20, 0xBFC9C4);

    lat_value = make_label(35, 102, &lv_font_montserrat_16, 0xFFFFFF, LV_TEXT_ALIGN_RIGHT);
    lv_obj_set_width(lat_value, 40);
    lv_label_set_long_mode(lat_value, LV_LABEL_LONG_CLIP);
    lv_label_set_text(lat_value, "LAT");
    for (int i = 0; i < 10; i++)
        lat_digits[i] = make_digit(79 + i * 12, 102, &lv_font_montserrat_16, 0xFFFFFF);

    lon_value = make_label(29, 127, &lv_font_montserrat_16, 0xFFFFFF, LV_TEXT_ALIGN_RIGHT);
    lv_obj_set_width(lon_value, 40);
    lv_label_set_long_mode(lon_value, LV_LABEL_LONG_CLIP);
    lv_label_set_text(lon_value, "LON");
    for (int i = 0; i < 11; i++)
        lon_digits[i] = make_digit(73 + i * 12, 127, &lv_font_montserrat_16, 0xFFFFFF);

    alt_value = make_label(38, 152, &lv_font_montserrat_16, 0xFFFFFF, LV_TEXT_ALIGN_RIGHT);
    lv_obj_set_width(alt_value, 40);
    lv_label_set_long_mode(alt_value, LV_LABEL_LONG_CLIP);
    lv_label_set_text(alt_value, "ALT");
    for (int i = 0; i < 6; i++)
        alt_digits[i] = make_digit(94 + i * 12, 152, &lv_font_montserrat_16, 0xFFFFFF);
    alt_unit = make_label(170, 152, &lv_font_montserrat_16, 0xFFFFFF, LV_TEXT_ALIGN_LEFT);
    lv_obj_set_width(alt_unit, 30);
    lv_label_set_text(alt_unit, "m");

    hdop_label = make_label(59, 178, &lv_font_montserrat_14, 0xD4D8DF, LV_TEXT_ALIGN_RIGHT);
    lv_obj_set_width(hdop_label, 54);
    lv_label_set_long_mode(hdop_label, LV_LABEL_LONG_CLIP);
    lv_label_set_text(hdop_label, "HDOP");
    for (int i = 0; i < 5; i++)
        hdop_digits[i] = make_digit(117 + i * 12, 178, &lv_font_montserrat_14, 0xD4D8DF);

    speed_label = make_label(24, 198, &lv_font_montserrat_14, 0xD4D8DF, LV_TEXT_ALIGN_RIGHT);
    lv_obj_set_width(speed_label, 54);
    lv_label_set_long_mode(speed_label, LV_LABEL_LONG_CLIP);
    lv_label_set_text(speed_label, "SPD");
    for (int i = 0; i < 5; i++)
        speed_digits[i] = make_digit(84 + i * 12, 198, &lv_font_montserrat_14, 0xD4D8DF);
    speed_unit = make_label(146, 198, &lv_font_montserrat_14, 0xD4D8DF, LV_TEXT_ALIGN_LEFT);
    lv_obj_set_width(speed_unit, 60);
    lv_label_set_text(speed_unit, "km/h");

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

double fixed_latitude(double value)
{
    if (!isfinite(value)) return 0.0;
    if (value > 90.0) return 90.0;
    if (value < -90.0) return -90.0;
    return value;
}

double fixed_longitude(double value)
{
    if (!isfinite(value)) return 0.0;
    if (value > 180.0) return 180.0;
    if (value < -180.0) return -180.0;
    return value;
}

void set_digit_text(lv_obj_t** digits, lv_coord_t count, const char* text)
{
    lv_coord_t text_length = (lv_coord_t)strlen(text);
    for (lv_coord_t i = 0; i < count; i++)
    {
        char value[2] = {i < text_length ? text[i] : ' ', '\0'};
        lv_label_set_text(digits[i], value);
    }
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

    ui::updateHeartbeatIndicator(heartbeat_line, data.telemetry_connected, data.heartbeat_seq);

    update_compass(data.has_heading ? data.heading_deg : 0.0f);
    lv_label_set_text(fix_label, fix_text(data.fix_type));
    uint32_t state_color = fix_color(data.fix_type);
    lv_obj_set_style_text_color(fix_label, lv_color_hex(state_color), 0);
    lv_obj_set_style_border_color(fix_label, lv_color_hex(state_color), 0);
    lv_obj_set_style_bg_color(fix_label, lv_color_hex(state_color), 0);
    lv_obj_set_style_bg_opa(fix_label, LV_OPA_20, 0);
    char text[16];
    uint32_t satellites = data.satellites > 99 ? 99 : data.satellites;
    snprintf(text, sizeof(text), "%02lu", (unsigned long)satellites);
    set_digit_text(satellite_digits, 2, text);

    snprintf(text, sizeof(text), "%+09.6f", fixed_latitude(data.lat_deg));
    set_digit_text(lat_digits, 10, text);

    snprintf(text, sizeof(text), "%+010.6f", fixed_longitude(data.lon_deg));
    set_digit_text(lon_digits, 11, text);

    float altitude = isfinite(data.alt_m) ? data.alt_m : 0.0f;
    if (altitude > 9999.9f) altitude = 9999.9f;
    if (altitude < -999.9f) altitude = -999.9f;
    snprintf(text, sizeof(text), "%06.1f", altitude);
    set_digit_text(alt_digits, 6, text);

    if (data.has_hdop)
    {
        float hdop = isfinite(data.hdop) ? data.hdop : 0.0f;
        if (hdop < 0.0f) hdop = 0.0f;
        if (hdop > 99.99f) hdop = 99.99f;
        snprintf(text, sizeof(text), "%5.2f", hdop);
        set_digit_text(hdop_digits, 5, text);
    }
    else
    {
        set_digit_text(hdop_digits, 5, "--.--");
    }
    if (data.has_speed)
    {
        float speed = isfinite(data.speed_mps) ? data.speed_mps * 3.6f : 0.0f;
        if (speed < 0.0f) speed = 0.0f;
        if (speed > 999.9f) speed = 999.9f;
        snprintf(text, sizeof(text), "%5.1f", speed);
        set_digit_text(speed_digits, 5, text);
    }
    else
    {
        set_digit_text(speed_digits, 5, "---.-");
    }
}

GnssStatusUiConfig& config()
{
    return ui_config;
}
}
