#include "drivers/TouchDriver.h"


namespace
{

TouchGesture decodeRawGesture(uint8_t raw_gesture)
{
    switch (raw_gesture)
    {
        case 0x01: return TouchGesture::SWIPE_DOWN;
        case 0x02: return TouchGesture::SWIPE_UP;
        case 0x03: return TouchGesture::SWIPE_LEFT;
        case 0x04: return TouchGesture::SWIPE_RIGHT;
        case 0x05: return TouchGesture::TAP;
        case 0x0B: return TouchGesture::DOUBLE_TAP;
        case 0x0C: return TouchGesture::LONG_PRESS;
        default:   return TouchGesture::NONE;
    }
}

TouchGesture rotateGesture180(TouchGesture gesture)
{
    switch (gesture)
    {
        case TouchGesture::SWIPE_UP:    return TouchGesture::SWIPE_DOWN;
        case TouchGesture::SWIPE_DOWN:  return TouchGesture::SWIPE_UP;
        case TouchGesture::SWIPE_LEFT:  return TouchGesture::SWIPE_RIGHT;
        case TouchGesture::SWIPE_RIGHT: return TouchGesture::SWIPE_LEFT;
        default:                        return gesture;
    }
}

} // namespace


TouchDriver::TouchDriver()
    : pin_sda(4), pin_scl(5), pin_rst(1), pin_irq(0)
{
}


void IRAM_ATTR TouchDriver::onInterrupt(void* arg)
{
    TouchDriver* self = static_cast<TouchDriver*>(arg);
    if (self != nullptr)
    {
        self->irq_pending = true;
    }
}


bool TouchDriver::begin(int sda, int scl, int rst, int irq, bool rotate180_input)
{
    pin_sda = sda;
    pin_scl = scl;
    pin_rst = rst;
    pin_irq = irq;
    rotate180 = rotate180_input;

    // Hardware reset sequence for CST816D
    if (pin_rst >= 0)
    {
        pinMode(pin_rst, OUTPUT);
        digitalWrite(pin_rst, LOW);
        delay(20);
        digitalWrite(pin_rst, HIGH);
        delay(150);
    }

    if (pin_irq >= 0)
    {
        pinMode(pin_irq, INPUT_PULLUP);
        attachInterruptArg(digitalPinToInterrupt(pin_irq), onInterrupt, this, FALLING);
    }

    Wire.begin(pin_sda, pin_scl, 400000);
    Wire.setTimeOut(50); // Prevent I2C calls from ever blocking indefinitely

    // Test communication
    Wire.beginTransmission(CST816_ADDR);
    return (Wire.endTransmission(true) == 0);
}


bool TouchDriver::readRegisters(uint8_t& raw_gesture, uint8_t& points, uint8_t& x_high, uint8_t& x_low, uint8_t& y_high, uint8_t& y_low)
{
    Wire.beginTransmission(CST816_ADDR);
    Wire.write(0x01);
    if (Wire.endTransmission(true) != 0)
    {
        return false;
    }

    if (Wire.requestFrom((int)CST816_ADDR, 6, true) != 6)
    {
        return false;
    }

    raw_gesture = Wire.read();
    points      = Wire.read();
    x_high      = Wire.read();
    x_low       = Wire.read();
    y_high      = Wire.read();
    y_low       = Wire.read();
    return true;
}


bool TouchDriver::update()
{
    current_gesture = TouchGesture::NONE;
    uint32_t now = millis();

    // Only read I2C when a hardware touch interrupt fired (or INT is active LOW),
    // OR periodically while a finger is held down.
    // When idle, zero I2C traffic occurs so we never conflict with CST816D auto-sleep.
    bool has_irq = irq_pending;
    if (!has_irq && !is_touching)
    {
        if (pin_irq >= 0 && digitalRead(pin_irq) == LOW && (now - last_poll_time >= 15))
        {
            has_irq = true;
        }
        else
        {
            return false;
        }
    }

    if (!has_irq && (now - last_poll_time < 20))
    {
        return false;
    }

    irq_pending = false;
    last_poll_time = now;

    uint8_t raw_gesture = 0;
    uint8_t points = 0;
    uint8_t x_high = 0, x_low = 0, y_high = 0, y_low = 0;
    bool packet_valid = readRegisters(raw_gesture, points, x_high, x_low, y_high, y_low);

    // Event type in upper 2 bits of byte 2: 0=Down, 1=Up/Release, 2=Contact/Move
    uint8_t event_type = (x_high >> 6) & 0x03;
    bool active_contact = packet_valid && (points > 0) && (event_type != 1);

    if (active_contact)
    {
        // User is actively touching the glass
        touch_x = ((x_high & 0x0F) << 8) | x_low;
        touch_y = ((y_high & 0x0F) << 8) | y_low;
        if (rotate180)
        {
            touch_x = 239 - touch_x;
            touch_y = 239 - touch_y;
        }
        last_touch_seen_ms = now;

        if (!is_touching)
        {
            // Initial contact
            is_touching = true;
            start_x = touch_x;
            start_y = touch_y;
            touch_start_time = now;
            pending_gesture = TouchGesture::NONE;
        }

        if ((now - touch_start_time) >= 2000 &&
            pending_gesture == TouchGesture::NONE)
        {
            pending_gesture = TouchGesture::LONG_PRESS;
        }

        // Latch any hardware gesture detected during the continuous swipe
        if (pending_gesture == TouchGesture::NONE && raw_gesture != 0)
        {
            pending_gesture = decodeRawGesture(raw_gesture);
            if (rotate180)
            {
                pending_gesture = rotateGesture180(pending_gesture);
            }
        }

        // Never emit an event while the finger is actively in contact
        return false;
    }
    else
    {
        // Release detected via explicit Up/0-points packet OR 80ms silence timeout
        bool explicit_release = packet_valid && ((event_type == 1) || (points == 0));

        // Capture coordinates and gesture from an explicit release packet (e.g., quick tap)
        if (explicit_release)
        {
            if (event_type == 1 || points > 0)
            {
                touch_x = ((x_high & 0x0F) << 8) | x_low;
                touch_y = ((y_high & 0x0F) << 8) | y_low;
                if (rotate180)
                {
                    touch_x = 239 - touch_x;
                    touch_y = 239 - touch_y;
                }
            }
            if (pending_gesture == TouchGesture::NONE && raw_gesture != 0)
            {
                pending_gesture = decodeRawGesture(raw_gesture);
                if (rotate180)
                {
                    pending_gesture = rotateGesture180(pending_gesture);
                }
            }
        }

        if ((is_touching && (explicit_release || (now - last_touch_seen_ms >= 80))) ||
            (!is_touching && explicit_release && pending_gesture != TouchGesture::NONE))
        {
            is_touching = false;

            // Fallback displacement vector calculation if hardware didn't flag a gesture
            if (pending_gesture == TouchGesture::NONE)
            {
                int16_t dx = touch_x - start_x;
                int16_t dy = touch_y - start_y;
                uint32_t duration = now - touch_start_time;

                if (abs(dx) > 35 && abs(dx) > abs(dy))
                {
                    pending_gesture = (dx < 0) ? TouchGesture::SWIPE_LEFT : TouchGesture::SWIPE_RIGHT;
                }
                else if (abs(dy) > 35 && abs(dy) > abs(dx))
                {
                    pending_gesture = (dy < 0) ? TouchGesture::SWIPE_UP : TouchGesture::SWIPE_DOWN;
                }
                else if (abs(dx) < 25 && abs(dy) < 25 && duration < 600)
                {
                    pending_gesture = TouchGesture::TAP;
                }
            }

            // Cooldown debounce check
            if (pending_gesture != TouchGesture::NONE && (now - last_gesture_time >= 300))
            {
                current_gesture = pending_gesture;
                pending_gesture = TouchGesture::NONE;
                last_gesture_time = now;
                return true;
            }

            pending_gesture = TouchGesture::NONE;
        }

        return false;
    }
}


const char* TouchDriver::gestureToString(TouchGesture gesture)
{
    switch (gesture)
    {
        case TouchGesture::SWIPE_LEFT:   return "SWIPE_LEFT";
        case TouchGesture::SWIPE_RIGHT:  return "SWIPE_RIGHT";
        case TouchGesture::SWIPE_UP:     return "SWIPE_UP";
        case TouchGesture::SWIPE_DOWN:   return "SWIPE_DOWN";
        case TouchGesture::TAP:          return "TAP";
        case TouchGesture::DOUBLE_TAP:   return "DOUBLE_TAP";
        case TouchGesture::LONG_PRESS:   return "LONG_PRESS";
        default:                         return "NONE";
    }
}
