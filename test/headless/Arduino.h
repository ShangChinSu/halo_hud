#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
uint32_t millis(void);
uint32_t micros(void);
#ifdef __cplusplus
}
#endif

inline void delay(uint32_t ms)
{
    (void)ms;
}

#ifdef __cplusplus
#include <cstddef>
#include <cstdio>

using byte = uint8_t;

template<typename T>
T constrain(T value, T low, T high)
{
    return value < low ? low : (value > high ? high : value);
}

class HeadlessSerial
{
public:
    void println(const char* text) { std::puts(text); }

    template<typename... Args>
    void printf(const char* format, Args... args)
    {
        std::printf(format, args...);
    }
};

extern HeadlessSerial Serial;
#endif
