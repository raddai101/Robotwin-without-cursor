#pragma once
#include "Arduino.h"
#include <functional>
typedef enum { WStype_ERROR, WStype_DISCONNECTED, WStype_CONNECTED, WStype_TEXT, WStype_BIN } WStype_t;
struct WebSocketsServer { WebSocketsServer(uint16_t); void begin(); void loop(); void onEvent(std::function<void(uint8_t, WStype_t, uint8_t*, size_t)>);
  bool sendTXT(uint8_t, const char*, size_t); bool broadcastTXT(const char*, size_t); uint8_t connectedClients(); void enableHeartbeat(uint32_t, uint32_t, uint8_t); };
