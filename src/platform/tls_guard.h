// One HTTPS request at a time on the Pico W.
//
// arduino-pico runs BearSSL on a single shared "stack thunk", so two TLS
// sessions in different FreeRTOS tasks (the monitor's price/pool lookups and
// the webhook alerts) would overwrite each other's stack. NM_TLS_GUARD() at the
// top of a block holds a global lock until the block ends. Declare it BEFORE
// the HTTPClient / WiFiClientSecure objects so it is released after they close.
// On ESP32 (mbedTLS, per-session stacks) it compiles to nothing.
#pragma once

#ifdef ARDUINO_ARCH_RP2040
#include <FreeRTOS.h>
#include <semphr.h>
SemaphoreHandle_t nm_tls_mutex();
struct NmTlsGuard {
    NmTlsGuard()  { xSemaphoreTake(nm_tls_mutex(), portMAX_DELAY); }
    ~NmTlsGuard() { xSemaphoreGive(nm_tls_mutex()); }
    NmTlsGuard(const NmTlsGuard&) = delete;
    NmTlsGuard& operator=(const NmTlsGuard&) = delete;
};
#define NM_TLS_GUARD() NmTlsGuard nm_tls_guard_
#else
#define NM_TLS_GUARD() do {} while (0)
#endif
