// Pico W: ESP-IDF NVS look-alike for the stats mining.cpp saves (best diff,
// shares, uptime...). One namespace ("state") is all the miner uses; its keys
// live in RAM and the whole set is rewritten to /nvs_<namespace>.bin on every
// set, so each value is on flash as soon as the call returns, like real NVS.
#ifdef ARDUINO_ARCH_RP2040

#include <Arduino.h>
#include <LittleFS.h>
#include <string.h>
#include "nvs_flash.h"

namespace {
const uint8_t NM_NVS_MAGIC = 0xA7;
const size_t  KEY_MAX = 16;   // NVS keys are at most 15 chars
const size_t  VAL_MAX = 16;   // largest value the miner stores is 8 bytes
const size_t  MAX_KEYS = 16;

struct Entry { char key[KEY_MAX]; uint8_t len; uint8_t val[VAL_MAX]; };
struct Space { char path[24]; Entry e[MAX_KEYS]; uint8_t n; bool open; };
Space s_space;   // single namespace
SemaphoreHandle_t s_mx = nullptr;

void lock()   { if (!s_mx) s_mx = xSemaphoreCreateMutex(); xSemaphoreTake(s_mx, portMAX_DELAY); }
void unlock() { xSemaphoreGive(s_mx); }

void load() {
    s_space.n = 0;
    File f = LittleFS.open(s_space.path, "r");
    if (!f) return;
    uint8_t magic = 0, n = 0;
    if (f.read(&magic, 1) == 1 && magic == NM_NVS_MAGIC && f.read(&n, 1) == 1) {
        for (uint8_t i = 0; i < n && i < MAX_KEYS; i++) {
            if (f.read((uint8_t*)&s_space.e[i], sizeof(Entry)) != sizeof(Entry)) break;
            s_space.e[i].key[KEY_MAX - 1] = 0;
            if (s_space.e[i].len > VAL_MAX) break;
            s_space.n = i + 1;
        }
    }
    f.close();
}

esp_err_t save() {
    File f = LittleFS.open(s_space.path, "w");
    if (!f) return ESP_FAIL;
    f.write(&NM_NVS_MAGIC, 1);
    f.write(&s_space.n, 1);
    f.write((const uint8_t*)s_space.e, sizeof(Entry) * s_space.n);
    f.close();
    return ESP_OK;
}

Entry* find(const char* key) {
    for (uint8_t i = 0; i < s_space.n; i++)
        if (strncmp(s_space.e[i].key, key, KEY_MAX) == 0) return &s_space.e[i];
    return nullptr;
}

esp_err_t setRaw(const char* key, const void* val, size_t len) {
    if (!s_space.open || strlen(key) >= KEY_MAX || len > VAL_MAX) return ESP_ERR_INVALID_ARG;
    lock();
    Entry* e = find(key);
    if (!e) {
        if (s_space.n >= MAX_KEYS) { unlock(); return ESP_ERR_NO_MEM; }
        e = &s_space.e[s_space.n++];
        memset(e, 0, sizeof(*e));
        strncpy(e->key, key, KEY_MAX - 1);
    }
    e->len = (uint8_t)len;
    memcpy(e->val, val, len);
    esp_err_t r = save();
    unlock();
    return r;
}

esp_err_t getRaw(const char* key, void* out, size_t len) {
    if (!s_space.open) return ESP_ERR_INVALID_ARG;
    lock();
    Entry* e = find(key);
    esp_err_t r = ESP_ERR_NVS_NOT_FOUND;
    if (e && e->len == len) { memcpy(out, e->val, len); r = ESP_OK; }
    unlock();
    return r;
}
}  // namespace

esp_err_t nvs_flash_init() { return LittleFS.begin() ? ESP_OK : ESP_FAIL; }
esp_err_t nvs_flash_erase() {
    if (s_space.open) { s_space.n = 0; LittleFS.remove(s_space.path); }
    return ESP_OK;
}

esp_err_t nvs_open(const char* ns, nvs_open_mode_t, nvs_handle_t* out) {
    if (!LittleFS.begin()) return ESP_FAIL;
    lock();
    snprintf(s_space.path, sizeof(s_space.path), "/nvs_%.12s.bin", ns);
    load();
    s_space.open = true;
    unlock();
    if (out) *out = 1;
    return ESP_OK;
}

esp_err_t nvs_get_blob(nvs_handle_t, const char* key, void* out, size_t* len) {
    if (!len) return ESP_ERR_INVALID_ARG;
    return getRaw(key, out, *len);
}
esp_err_t nvs_set_blob(nvs_handle_t, const char* key, const void* v, size_t len) { return setRaw(key, v, len); }
esp_err_t nvs_get_u32(nvs_handle_t, const char* key, uint32_t* out) { return getRaw(key, out, sizeof(*out)); }
esp_err_t nvs_set_u32(nvs_handle_t, const char* key, uint32_t v) { return setRaw(key, &v, sizeof(v)); }
esp_err_t nvs_get_u64(nvs_handle_t, const char* key, uint64_t* out) { return getRaw(key, out, sizeof(*out)); }
esp_err_t nvs_set_u64(nvs_handle_t, const char* key, uint64_t v) { return setRaw(key, &v, sizeof(v)); }
esp_err_t nvs_erase_all(nvs_handle_t) {
    lock(); s_space.n = 0; esp_err_t r = save(); unlock(); return r;
}
esp_err_t nvs_commit(nvs_handle_t) { return ESP_OK; }
void nvs_close(nvs_handle_t) {}

#endif  // ARDUINO_ARCH_RP2040
