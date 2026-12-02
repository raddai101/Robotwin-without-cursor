#pragma once
#include "Arduino.h"
#include <functional>
enum HTTPMethod { HTTP_GET };
struct WebServer { WebServer(int); void on(const char*, HTTPMethod, std::function<void()>); void onNotFound(std::function<void()>); void begin(); void handleClient();
  void sendHeader(const char*, const char*, bool first = false); void send(int, const char*, const char*); void send(int); void send_P(int, const char*, PGM_P, size_t); };
