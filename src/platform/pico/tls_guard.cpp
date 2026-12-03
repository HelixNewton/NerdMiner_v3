// Pico W: the lock behind NM_TLS_GUARD() (see src/platform/tls_guard.h).
#ifdef ARDUINO_ARCH_RP2040
#include "../tls_guard.h"
static SemaphoreHandle_t s_tls = xSemaphoreCreateMutex();   // created at startup
SemaphoreHandle_t nm_tls_mutex() { return s_tls; }
#endif
