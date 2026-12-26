#pragma once

#include <Arduino.h>
#include <WiFi.h>


namespace wifi
{


constexpr const char* SSID = "SPW_X12_866e96";
constexpr const char* PASSWORD = "9c4d50c712a75";

void initialization();
void retryConnect();
uint8_t lastDisconnectReason();
int8_t scannedRssi();
int scannedAuthMode();


} // namespace wifi