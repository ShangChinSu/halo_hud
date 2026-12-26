#pragma once

#include <Arduino.h>
#include <stddef.h>
#include <stdint.h>

class SerialByteTransport
{
public:
    void begin(uint32_t baudrate = 115200);
    int available() const;
    int read();
    size_t write(const uint8_t *data, size_t length);
};
