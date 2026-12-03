// Raspberry Pi Pico W (RP2040) compatibility layer.
//
// Force-included into every project source file by the Pico-W env
// (build_src_flags = -include ...). It maps the handful of ESP32 / ESP-IDF
// calls NerdMiner uses onto the arduino-pico core (earlephilhower) running
// FreeRTOS SMP, so the shared miner code builds unchanged on both chips.
// Shim headers for ESP-only includes live in src/platform/pico/include/.
#pragma once

#ifdef ARDUINO_ARCH_RP2040

#include <Arduino.h>

#ifdef __cplusplus
#include <FreeRTOS.h>
#include <task.h>
#include <semphr.h>

// ── Memory placement ───────────────────────────────────────────────────────
// Hot SHA-256 loops run from RAM instead of through the XIP flash cache.
#ifndef IRAM_ATTR
#define IRAM_ATTR __attribute__((section(".time_critical.nerdminer")))
#endif
#ifndef DRAM_ATTR
#define DRAM_ATTR
#endif
#ifndef likely
#define likely(x)   __builtin_expect(!!(x), 1)
#endif
#ifndef unlikely
#define unlikely(x) __builtin_expect(!!(x), 0)
#endif
#ifndef IRAM_DATA_ATTR
#define IRAM_DATA_ATTR
#endif

// ESP-IDF logging (esp_log_write) is implicitly available on the ESP32 core
#include <esp_log.h>

// ── Task creation ──────────────────────────────────────────────────────────
// ESP-IDF stack sizes are in BYTES; vanilla FreeRTOS counts WORDS (4 bytes).
// Passing ESP numbers straight through would quadruple every stack and run the
// RP2040's 264 KB of RAM dry, so convert here. Core pinning is dropped: on the
// ESP32 everything network-related is pinned to the "WiFi core", which has no
// meaning on the RP2040; the SMP scheduler balances the two cores itself.
static inline BaseType_t nm_xTaskCreate(TaskFunction_t fn, const char* name, uint32_t stackBytes,
                                        void* param, UBaseType_t prio, TaskHandle_t* handle) {
    return xTaskCreate(fn, name, (configSTACK_DEPTH_TYPE)((stackBytes + 3) / 4), param, prio, handle);
}
static inline BaseType_t nm_xTaskCreatePinnedToCore(TaskFunction_t fn, const char* name, uint32_t stackBytes,
                                                    void* param, UBaseType_t prio, TaskHandle_t* handle,
                                                    BaseType_t /*core*/) {
    return nm_xTaskCreate(fn, name, stackBytes, param, prio, handle);
}
#define xTaskCreate nm_xTaskCreate
#define xTaskCreatePinnedToCore nm_xTaskCreatePinnedToCore

static inline BaseType_t xPortGetCoreID() { return (BaseType_t)get_core_num(); }

#ifndef portTICK_RATE_MS
#define portTICK_RATE_MS portTICK_PERIOD_MS
#endif

// ── Task watchdog ──────────────────────────────────────────────────────────
// The ESP32 task watchdog only guards against a stuck miner task. The RP2040
// hardware watchdog is all-or-nothing, so leave it off; these become no-ops.
static inline void disableCore0WDT() {}
static inline void disableCore1WDT() {}

// ── ESP object (heap, chip info, restart) ──────────────────────────────────
struct NmEspCompat {
    uint32_t getHeapSize()      { return (uint32_t)rp2040.getTotalHeap(); }
    uint32_t getFreeHeap()      { return (uint32_t)rp2040.getFreeHeap(); }
    uint32_t getMinFreeHeap()   { return (uint32_t)rp2040.getFreeHeap(); }  // no low-water mark on RP2040
    const char* getChipModel()  { return "RP2040"; }
    uint32_t getCpuFreqMHz()    { return (uint32_t)(rp2040.f_cpu() / 1000000); }
    uint32_t getFlashChipSize() {
#ifdef PICO_FLASH_SIZE_BYTES
        return (uint32_t)PICO_FLASH_SIZE_BYTES;
#else
        return 2u * 1024u * 1024u;
#endif
    }
    const char* getSdkVersion() { return "arduino-pico " ARDUINO_PICO_VERSION_STR; }
    void restart()              { rp2040.reboot(); }
};
static NmEspCompat ESP;

static inline uint32_t esp_get_free_heap_size() { return (uint32_t)rp2040.getFreeHeap(); }
static inline void esp_restart() { rp2040.reboot(); }

// On-die temperature sensor
static inline float temperatureRead() { return analogReadTemp(); }

#endif  // __cplusplus
#endif  // ARDUINO_ARCH_RP2040
