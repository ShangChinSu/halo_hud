#pragma once

#include <esp_sntp.h>
#include "hud_config.h"


namespace system_config
{


constexpr const char* ntpServer1 = "pool.ntp.org";
constexpr const char* ntpServer2 = "time.nist.gov";
constexpr bool displayUpsideDown = false;

const long gmtOffset_sec = 9 * 3600; // GMT+9
const int daylightOffset_sec = 0;


} // namespace system