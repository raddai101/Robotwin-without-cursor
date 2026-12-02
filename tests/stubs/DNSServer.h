#pragma once
#include "Arduino.h"
struct DNSServer { bool start(uint16_t, const std::string&, const IPAddress&); void processNextRequest(); };
