#pragma once

#include <Arduino.h>
#include <Wire.h>
#include "events.h"


class TouchDriver
{
public:
    TouchDriver();

    bool begin(int sda, int scl, int rst, int irq, bool rotate180 = false);
    bool update();

    TouchGesture getGesture() const { return current_gesture; }
    bool isTouched() const { return is_touching; }
    int16_t getX() const { return touch_x; }
    int16_t getY() const { return touch_y; }

    static const char* gestureToString(TouchGesture gesture);

private:
    static void IRAM_ATTR onInterrupt(void* arg);
    bool readRegisters(uint8_t& raw_gesture, uint8_t& points, uint8_t& x_high, uint8_t& x_low, uint8_t& y_high, uint8_t& y_low);

    int pin_sda;
    int pin_scl;
    int pin_rst;
    int pin_irq;
    bool rotate180 = false;

    volatile bool irq_pending = false;

    TouchGesture current_gesture = TouchGesture::NONE;
    TouchGesture pending_gesture = TouchGesture::NONE;

    bool is_touching = false;

    int16_t touch_x = 0;
    int16_t touch_y = 0;
    int16_t start_x = 0;
    int16_t start_y = 0;

    uint32_t last_poll_time = 0;
    uint32_t last_touch_seen_ms = 0;
    uint32_t last_gesture_time = 0;
    uint32_t touch_start_time = 0;

    static constexpr uint8_t CST816_ADDR = 0x15;
};
