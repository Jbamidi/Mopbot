#pragma once
#include <stdint.h>
#include <stddef.h>
typedef bool boolean;
extern "C" uint32_t platform_millis(void);
inline uint32_t millis() { return platform_millis(); }
