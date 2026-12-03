// Pico W shim: there are no ESP OTA partitions, so the web UI's otaCapable()
// sees NULL and reports OTA as unavailable. Pico W firmware is flashed over
// USB by dragging the .uf2 file onto the RPI-RP2 drive.
#pragma once
#include <stddef.h>
typedef struct nm_esp_partition esp_partition_t;
static inline const esp_partition_t* esp_ota_get_next_update_partition(const esp_partition_t*) { return NULL; }
static inline const esp_partition_t* esp_ota_get_running_partition() { return NULL; }
