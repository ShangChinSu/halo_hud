#pragma once

#include <Arduino_GFX_Library.h>


namespace ui
{

/**
 * @brief Draws a single 6-degree segment (index 0..59, clockwise from 12 o'clock)
 *        of the 240x240 display's outer circular progress ring (r = 114..118).
 */
void drawRingSegment(Arduino_GFX* gfx, int seg_index, uint16_t color);

/**
 * @brief Draws centered page indicator dots near the bottom of the circular screen.
 */
void drawPageDots(Arduino_GFX* gfx, size_t active_index, size_t total_count, uint16_t active_color);

} // namespace ui
