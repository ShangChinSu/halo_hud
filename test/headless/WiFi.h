#pragma once

#include <stdint.h>

constexpr int WL_CONNECTED = 3;

class WiFiClass
{
public:
    int status() const { return WL_CONNECTED; }
};

extern WiFiClass WiFi;
