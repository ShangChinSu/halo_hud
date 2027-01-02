#pragma once

#include <lvgl.h>
#include <stdint.h>

namespace ui
{
lv_obj_t* createHeartbeatIndicator(lv_obj_t* parent);
void updateHeartbeatIndicator(lv_obj_t* indicator, bool connected, uint32_t seq);
}
