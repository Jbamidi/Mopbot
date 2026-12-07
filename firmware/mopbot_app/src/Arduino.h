#pragma once
#include <stdint.h>
#include <stddef.h>
typedef bool boolean;
extern "C" uint32_t platform_now(void);
extern "C" void platform_background(void);
inline uint32_t millis() { platform_background(); return platform_now(); }
