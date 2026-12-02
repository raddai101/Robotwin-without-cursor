#pragma once
#include "Arduino.h"
struct TwoWire { bool begin(int, int, uint32_t); void setTimeOut(uint16_t); void beginTransmission(uint8_t); size_t write(uint8_t); size_t write(const uint8_t*, size_t); uint8_t endTransmission(); };
extern TwoWire Wire;
