// Pico W shim: the ESP32 code stores its config on SPIFFS. arduino-pico has no
// SPIFFS, so this wraps LittleFS with the same calls (begin(formatOnFail) etc.).
// The filesystem size comes from board_build.filesystem_size in platformio.ini.
#pragma once
#include <FS.h>
#include <LittleFS.h>

class NmSpiffsCompat {
public:
    bool begin(bool formatOnFail = false) {
        if (LittleFS.begin()) return true;
        if (!formatOnFail) return false;
        LittleFS.format();
        return LittleFS.begin();
    }
    void end() { LittleFS.end(); }
    bool format() { return LittleFS.format(); }
    bool exists(const char* path) { return LittleFS.exists(path); }
    bool exists(const String& path) { return LittleFS.exists(path); }
    bool remove(const char* path) { return LittleFS.remove(path); }
    bool remove(const String& path) { return LittleFS.remove(path); }
    fs::File open(const char* path, const char* mode = "r") { return LittleFS.open(path, mode); }
    fs::File open(const String& path, const char* mode = "r") { return LittleFS.open(path, mode); }
};
static NmSpiffsCompat SPIFFS;
