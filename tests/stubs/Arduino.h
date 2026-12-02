#pragma once
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string>
#define HIGH 1
#define LOW 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define CHANGE 3
#define PROGMEM
#define PGM_P const char*
#define IRAM_ATTR
uint32_t millis(); uint32_t micros();
void pinMode(int, int); void digitalWrite(int, int); int digitalRead(int);
int digitalPinToInterrupt(int); void attachInterrupt(int, void (*)(), int);
struct IPAddress { IPAddress() {} IPAddress(int, int, int, int) {} std::string toString() const { return ""; } };
struct String_ { };
struct SerialClass { void begin(int); void println(const char*); void printf(const char*, ...) __attribute__((format(printf, 2, 3))); };
extern SerialClass Serial;
struct EspClass { uint32_t getFreeHeap(); };
extern EspClass ESP;
