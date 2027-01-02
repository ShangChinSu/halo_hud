#include "ui/HeartbeatIndicator.h"

namespace
{
constexpr lv_coord_t HEARTBEAT_X = 178;
constexpr lv_coord_t HEARTBEAT_Y = 56;
constexpr lv_coord_t HEARTBEAT_SIZE = 12;
}

namespace ui
{
lv_obj_t* createHeartbeatIndicator(lv_obj_t* parent)
{
    lv_obj_t* indicator = lv_obj_create(parent);
    lv_obj_remove_style_all(indicator);
    lv_obj_set_pos(indicator, HEARTBEAT_X, HEARTBEAT_Y);
    lv_obj_set_size(indicator, HEARTBEAT_SIZE, HEARTBEAT_SIZE);
    lv_obj_set_style_radius(indicator, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(indicator, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(indicator, lv_color_hex(0xFF5555), 0);
    lv_obj_set_style_border_width(indicator, 0, 0);
    lv_obj_set_style_outline_width(indicator, 0, 0);
    lv_obj_set_style_shadow_width(indicator, 0, 0);
    return indicator;
}

void updateHeartbeatIndicator(lv_obj_t* indicator, bool connected, uint32_t seq)
{
    (void)seq;
    if (indicator == nullptr) return;
    lv_obj_set_style_bg_color(indicator,
                              connected ? lv_color_hex(0x20FF7A)
                                        : lv_color_hex(0xFF5555),
                              0);
}
}
