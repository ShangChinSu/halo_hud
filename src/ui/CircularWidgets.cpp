#include "ui/CircularWidgets.h"
#include "ui/IScreen.h"
#include <cmath>


namespace ui
{

void drawRingSegment(Arduino_GFX* gfx, int seg_index, uint16_t color)
{
    if (seg_index < 0 || seg_index >= 60) return;

    // 12 o'clock is -PI/2; each segment spans 6 degrees clockwise
    constexpr float cx = 120.0f;
    constexpr float cy = 120.0f;
    constexpr float r_in = 114.0f;
    constexpr float r_out = 118.0f;
    constexpr float deg_per_seg = 6.0f * (static_cast<float>(M_PI) / 180.0f);
    constexpr float start_offset = -static_cast<float>(M_PI) * 0.5f;

    float a0 = start_offset + static_cast<float>(seg_index) * deg_per_seg;
    float a1 = start_offset + static_cast<float>(seg_index + 1) * deg_per_seg;

    int16_t ix0 = static_cast<int16_t>(roundf(cx + r_in * cosf(a0)));
    int16_t iy0 = static_cast<int16_t>(roundf(cy + r_in * sinf(a0)));
    int16_t ox0 = static_cast<int16_t>(roundf(cx + r_out * cosf(a0)));
    int16_t oy0 = static_cast<int16_t>(roundf(cy + r_out * sinf(a0)));

    int16_t ix1 = static_cast<int16_t>(roundf(cx + r_in * cosf(a1)));
    int16_t iy1 = static_cast<int16_t>(roundf(cy + r_in * sinf(a1)));
    int16_t ox1 = static_cast<int16_t>(roundf(cx + r_out * cosf(a1)));
    int16_t oy1 = static_cast<int16_t>(roundf(cy + r_out * sinf(a1)));

    gfx->fillTriangle(ix0, iy0, ox0, oy0, ox1, oy1, color);
    gfx->fillTriangle(ix0, iy0, ox1, oy1, ix1, iy1, color);
}


void drawPageDots(Arduino_GFX* gfx, size_t active_index, size_t total_count, uint16_t active_color)
{
    if (total_count == 0) return;

    constexpr int16_t spacing = 16;
    constexpr int16_t dot_y = 215;
    int16_t total_span = static_cast<int16_t>((total_count - 1) * spacing);
    int16_t start_x = 120 - (total_span / 2);

    for (size_t i = 0; i < total_count; ++i)
    {
        int16_t x = start_x + static_cast<int16_t>(i * spacing);
        if (i == active_index)
        {
            gfx->fillCircle(x, dot_y, 3, active_color);
        }
        else
        {
            gfx->drawCircle(x, dot_y, 3, colors::DARKGREY);
        }
    }
}

} // namespace ui
