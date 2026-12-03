// Pico W shim: microsecond timer.
#pragma once
#include <stdint.h>
#include <pico/time.h>
static inline int64_t esp_timer_get_time() { return (int64_t)time_us_64(); }
