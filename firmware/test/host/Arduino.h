// Just enough of Arduino to run the real program on a computer. The clock only moves when the test moves it.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <strings.h>
extern uint64_t hostMicros;
extern time_t hostClock;
// Time goes on during a round, as on a real board. A clock that stood still once hid that a tap can be newer than the round's own time.
inline uint32_t millis() { hostMicros += 40; return uint32_t(hostMicros / 1000); }
inline uint32_t micros() { return uint32_t(hostMicros); }
inline void delay(uint32_t ms) { hostMicros += uint64_t(ms) * 1000; }
inline time_t hostTime(time_t*) { return hostClock ? hostClock + time_t(hostMicros / 1000000) : 0; }
#define time hostTime
uint32_t esp_random();
#define constrain(a, lo, hi) ((a) < (lo) ? (lo) : (a) > (hi) ? (hi) : (a))
#define SET_LOOP_TASK_STACK_SIZE(n) static_assert(true, "")
struct HostSerial { void begin(int) {} void flush() {} void println(const char* s) { ::puts(s); } int printf(const char* f, ...) { va_list a; va_start(a, f); int n = vprintf(f, a); va_end(a); return n; } };
extern HostSerial Serial;
struct HostEsp { unsigned getFreeHeap() { return 60000; } uint32_t getFreeSketchSpace() { return 1966080; } uint32_t getSketchSize() { return 1900000; } void restart() { puts("RESTART"); exit(3); } };
extern HostEsp ESP;
inline size_t heap_caps_get_free_size(int) { return 40000; }
inline size_t heap_caps_get_minimum_free_size(int) { return 30000; }
inline size_t heap_caps_get_largest_free_block(int) { return 20000; }
#define MALLOC_CAP_INTERNAL 1
#define MALLOC_CAP_8BIT 2
inline void configTime(int, int, const char*) {}
