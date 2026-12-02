#pragma once
#include "FreeRTOS.h"
TickType_t xTaskGetTickCount(); void vTaskDelayUntil(TickType_t*, TickType_t); void vTaskDelay(TickType_t);
BaseType_t xTaskCreatePinnedToCore(void (*)(void*), const char*, uint32_t, void*, int, TaskHandle_t*, int);
