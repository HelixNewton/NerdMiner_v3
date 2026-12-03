// Pico W shim: arduino-pico ships the ESP8266 mDNS responder (LEAmDNS),
// which offers the begin/addService/queryService/IP/port calls the web UI uses.
// Unlike the ESP32 one it must be serviced with MDNS.update() (done in webUI.cpp).
#pragma once
#include <ESP8266mDNS.h>
