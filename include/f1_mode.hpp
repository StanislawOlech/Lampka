#pragma once

#include "helper.hpp"
#include "c_wifi_con.hpp"

constexpr uint32_t F1_READ_PER_SEC = 2;
constexpr uint32_t F1_HISTORY_SIZE = 30;




void f1_mode_setup(Adafruit_NeoPixel* strip);

void f1_mode_loop(Adafruit_NeoPixel* strip, bool longPress);
