#pragma once

#include <WiFi.h>
#include <esp_wifi.h>

#include "helper.hpp"
#include "c_wifi_con.hpp"

constexpr uint8_t MAX_CH = 13; // EU/Poland 2.4 GHz channels 1–13
constexpr uint32_t READ_PER_SEC = 5;
constexpr uint32_t NUM_SEC_AVG  = 5;

void sniffer_mode_setup(Adafruit_NeoPixel* strip);

void sniffer_mode_loop(Adafruit_NeoPixel* strip);
