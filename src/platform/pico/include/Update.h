// Pico W shim: web OTA is disabled on the Pico W (see esp_ota_ops.h). The web
// UI refuses uploads before touching this object; it exists so the ESP32 OTA
// code still compiles.
#pragma once
#include <Arduino.h>
#define UPDATE_SIZE_UNKNOWN 0xFFFFFFFF
class NmUpdateStub {
public:
    bool begin(size_t) { return false; }
    size_t write(const uint8_t*, size_t) { return 0; }
    bool end(bool = false) { return false; }
    void abort() {}
    bool hasError() { return true; }
    bool isFinished() { return false; }
    const char* errorString() { return "Web updates are not supported on the Pico W. Flash the .uf2 over USB"; }
    void printError(Print& out) { out.println(errorString()); }
};
static NmUpdateStub Update;
