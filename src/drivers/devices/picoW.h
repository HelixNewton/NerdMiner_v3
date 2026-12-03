#ifndef _PICO_W_H
#define _PICO_W_H

// Raspberry Pi Pico W (RP2040 + CYW43439 WiFi). Headless: the onboard LED
// shows status (blinking = connecting / setup, solid = hashing) and stats are
// on the web dashboard and USB serial. The only button is BOOTSEL, handled in
// src/platform/pico/picoWifiManager.cpp (hold 5 s to erase settings).

#ifndef ACTIVE_LED
#define ACTIVE_LED HIGH
#endif

#ifndef INACTIVE_LED
#define INACTIVE_LED LOW
#endif

#ifndef LED_PIN
#define LED_PIN LED_BUILTIN   // wired to the WiFi chip; arduino-pico handles it
#endif

#define NO_DISPLAY

#endif
