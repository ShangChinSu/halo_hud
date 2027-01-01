#pragma once

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include <cmath>
#include <algorithm>

#define BLACK 0x0000
#define WHITE 0xFFFF
#define RED 0xF800
#define GREEN 0x07E0
#define BLUE 0x001F
#define CYAN 0x07FF
#define YELLOW 0xFFE0
#define ORANGE 0xFD20
#define LIGHTGREY 0xC618
#define DARKGREY 0x39E7

class Arduino_GFX
{
public:
    virtual ~Arduino_GFX() = default;
    uint16_t framebuffer[240 * 240] = {};
    uint16_t text_color = WHITE;
    uint16_t text_background = BLACK;
    int16_t cursor_x = 0;
    int16_t cursor_y = 0;
    uint8_t text_size = 1;

    void fillScreen(uint16_t color) { std::fill(framebuffer, framebuffer + 240 * 240, color); }
    void drawFastHLine(int16_t x, int16_t y, int16_t w, uint16_t color) { fillRect(x, y, w, 1, color); }
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
    void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
    void drawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t radius, uint16_t color);
    void fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t radius, uint16_t color);
    void drawCircle(int16_t x, int16_t y, int16_t r, uint16_t color);
    void fillCircle(int16_t x, int16_t y, int16_t r, uint16_t color);
    void fillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color);
    void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
    void setTextColor(uint16_t color) { text_color = color; }
    void setTextColor(uint16_t color, uint16_t background) { text_color = color; text_background = background; }
    void setTextSize(uint8_t size) { text_size = size; }
    void setCursor(int16_t x, int16_t y) { cursor_x = x; cursor_y = y; }
    void print(const char* text);
    void printf(const char* format, ...);
};

inline void Arduino_GFX::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
    for (int16_t yy = y; yy < y + h; ++yy)
        for (int16_t xx = x; xx < x + w; ++xx)
            if (xx >= 0 && xx < 240 && yy >= 0 && yy < 240)
                framebuffer[yy * 240 + xx] = color;
}

inline void Arduino_GFX::drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color)
{
    fillRect(x, y, w, 1, color);
    fillRect(x, y + h - 1, w, 1, color);
    fillRect(x, y, 1, h, color);
    fillRect(x + w - 1, y, 1, h, color);
}

inline void Arduino_GFX::drawRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t radius, uint16_t color)
{
    (void)radius;
    drawRect(x, y, w, h, color);
}

inline void Arduino_GFX::fillRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t radius, uint16_t color)
{
    (void)radius;
    fillRect(x, y, w, h, color);
}

inline void Arduino_GFX::drawCircle(int16_t cx, int16_t cy, int16_t r, uint16_t color)
{
    for (int16_t yy = -r; yy <= r; ++yy)
    {
        int16_t xx = static_cast<int16_t>(std::lround(std::sqrt(static_cast<float>(r * r - yy * yy))));
        fillRect(cx + xx, cy + yy, 1, 1, color);
        fillRect(cx - xx, cy + yy, 1, 1, color);
    }
}

inline void Arduino_GFX::fillCircle(int16_t cx, int16_t cy, int16_t r, uint16_t color)
{
    for (int16_t yy = -r; yy <= r; ++yy)
        fillRect(cx - r, cy + yy, r * 2 + 1, 1, color);
}

inline void Arduino_GFX::fillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color)
{
    int16_t min_x = x0, max_x = x0, min_y = y0, max_y = y0;
    int16_t xs[] = {x0, x1, x2};
    int16_t ys[] = {y0, y1, y2};
    for (int i = 1; i < 3; ++i)
    {
        min_x = min_x < xs[i] ? min_x : xs[i];
        max_x = max_x > xs[i] ? max_x : xs[i];
        min_y = min_y < ys[i] ? min_y : ys[i];
        max_y = max_y > ys[i] ? max_y : ys[i];
    }
    for (int16_t y = min_y; y <= max_y; ++y)
    {
        for (int16_t x = min_x; x <= max_x; ++x)
        {
            int32_t d1 = (x - x1) * (y0 - y1) - (x0 - x1) * (y - y1);
            int32_t d2 = (x - x2) * (y1 - y2) - (x1 - x2) * (y - y2);
            int32_t d3 = (x - x0) * (y2 - y0) - (x2 - x0) * (y - y0);
            if ((d1 >= 0 && d2 >= 0 && d3 >= 0) || (d1 <= 0 && d2 <= 0 && d3 <= 0))
                fillRect(x, y, 1, 1, color);
        }
    }
}

inline void Arduino_GFX::drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color)
{
    int16_t dx = std::abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int16_t dy = -std::abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int16_t err = dx + dy;
    while (true)
    {
        fillRect(x0, y0, 1, 1, color);
        if (x0 == x1 && y0 == y1) break;
        int16_t e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

inline void Arduino_GFX::print(const char* text)
{
    static const uint8_t digits[10][5] = {
        {0x3E,0x51,0x49,0x45,0x3E}, {0x00,0x42,0x7F,0x40,0x00},
        {0x42,0x61,0x51,0x49,0x46}, {0x22,0x49,0x49,0x49,0x36},
        {0x18,0x14,0x12,0x7F,0x10}, {0x27,0x45,0x45,0x45,0x39},
        {0x3C,0x4A,0x49,0x49,0x30}, {0x01,0x71,0x09,0x05,0x03},
        {0x36,0x49,0x49,0x49,0x36}, {0x06,0x49,0x49,0x29,0x1E}
    };
    static const uint8_t letters[26][5] = {
        {0x7E,0x11,0x11,0x11,0x7E}, {0x7F,0x49,0x49,0x49,0x36},
        {0x3E,0x41,0x41,0x41,0x22}, {0x7F,0x41,0x41,0x22,0x1C},
        {0x7F,0x49,0x49,0x49,0x41}, {0x7F,0x09,0x09,0x09,0x01},
        {0x3E,0x41,0x49,0x49,0x3A}, {0x7F,0x08,0x08,0x08,0x7F},
        {0x41,0x41,0x7F,0x41,0x41}, {0x20,0x40,0x41,0x3F,0x01},
        {0x7F,0x08,0x14,0x22,0x41}, {0x7F,0x40,0x40,0x40,0x40},
        {0x7F,0x02,0x0C,0x02,0x7F}, {0x7F,0x04,0x08,0x10,0x7F},
        {0x3E,0x41,0x41,0x41,0x3E}, {0x7F,0x09,0x09,0x09,0x06},
        {0x3E,0x41,0x51,0x21,0x5E}, {0x7F,0x09,0x19,0x29,0x46},
        {0x26,0x49,0x49,0x49,0x32}, {0x01,0x01,0x7F,0x01,0x01},
        {0x3F,0x40,0x40,0x40,0x3F}, {0x1F,0x20,0x40,0x20,0x1F},
        {0x7F,0x20,0x18,0x20,0x7F}, {0x63,0x14,0x08,0x14,0x63},
        {0x07,0x08,0x70,0x08,0x07}, {0x61,0x51,0x49,0x45,0x43}
    };
    for (const char* ch = text; *ch; ++ch)
    {
        unsigned char c = static_cast<unsigned char>(*ch);
        if (c == '\n') { cursor_x = 0; cursor_y += 8 * text_size; continue; }
        if (c < 32 || c > 127) c = '?';
        uint8_t pattern[5] = {};
        if (c >= 'a' && c <= 'z') c = c - 'a' + 'A';
        if (c >= 'A' && c <= 'Z')
        {
            std::memcpy(pattern, letters[c - 'A'], sizeof(pattern));
        }
        else if (c >= '0' && c <= '9')
        {
            std::memcpy(pattern, digits[c - '0'], sizeof(pattern));
        }
        else if (c == ':') { pattern[0]=0x36; pattern[1]=0x36; }
        else if (c == '.') { pattern[0]=0x40; pattern[1]=0x40; }
        else if (c == '-') { pattern[0]=pattern[1]=pattern[2]=pattern[3]=pattern[4]=0x08; }
        else if (c == '+') { pattern[0]=0x08; pattern[1]=0x08; pattern[2]=0x3E; pattern[3]=0x08; pattern[4]=0x08; }
        else if (c == '%') { pattern[0]=0x23; pattern[1]=0x13; pattern[2]=0x08; pattern[3]=0x64; pattern[4]=0x62; }
        else if (c == '/') { pattern[0]=0x20; pattern[1]=0x10; pattern[2]=0x08; pattern[3]=0x04; pattern[4]=0x02; }
        for (int col = 0; col < 5; ++col)
        {
            for (int row = 0; row < 7; ++row)
                if ((pattern[col] >> row) & 1)
                    fillRect(cursor_x + col * text_size, cursor_y + row * text_size,
                             text_size, text_size, text_color);
        }
        cursor_x += 6 * text_size;
    }
}

inline void Arduino_GFX::printf(const char* format, ...)
{
    char buffer[256];
    va_list args;
    va_start(args, format);
    std::vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    print(buffer);
}
