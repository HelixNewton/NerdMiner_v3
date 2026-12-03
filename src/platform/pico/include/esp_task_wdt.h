// Pico W shim: the ESP32 task watchdog has no RP2040 equivalent (see pico_compat.h).
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
static inline esp_err_t esp_task_wdt_init(uint32_t, bool) { return ESP_OK; }
static inline esp_err_t esp_task_wdt_add(void*) { return ESP_OK; }
static inline esp_err_t esp_task_wdt_delete(void*) { return ESP_OK; }
static inline esp_err_t esp_task_wdt_reset() { return ESP_OK; }
