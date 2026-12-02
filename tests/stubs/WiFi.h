#pragma once
#include "Arduino.h"
#define WIFI_AP 2
struct WiFiClass { void persistent(bool); bool mode(int); bool softAPConfig(IPAddress, IPAddress, IPAddress); bool softAP(const char*, const char*, int, int, int); bool setSleep(bool); IPAddress softAPIP(); uint8_t softAPgetStationNum(); };
extern WiFiClass WiFi;
