// Pico W shim: the RP2040 has two Cortex-M0+ cores, so NerdMiner starts two
// software miner tasks, as on a dual-core ESP32.
#pragma once
#define SOC_CPU_CORES_NUM 2
