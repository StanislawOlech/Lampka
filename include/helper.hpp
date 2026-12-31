#pragma once

#include <Adafruit_NeoPixel.h>

constexpr uint8_t LED_PIN = 2;
constexpr uint8_t BUTTON_PWR  = 1;
constexpr uint8_t BUTTON_MODE = 0;
constexpr uint16_t LED_COUNT = 30;
constexpr unsigned long BLINK_INTERVAL_MS = 500;
constexpr unsigned long DEBOUNCE_MS = 40;

enum class LampMode : uint8_t {
    DAYLIGHT = 0,
    SNIFFER  = 1,
    F1       = 2
};

inline void setStripColor(Adafruit_NeoPixel* strip, uint32_t color) {
    for (uint16_t i = 0; i < LED_COUNT; ++i) {
        strip->setPixelColor(i, color);
    }
    strip->show();
}

struct RGB {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

constexpr uint32_t rgb_conv(const uint8_t r, const uint8_t g, const uint8_t b) {
    return (uint32_t{r} << 16) | (uint32_t{g} << 8) | b;
}

constexpr uint32_t rgb_conv(RGB color) {
    return (uint32_t{color.r} << 16) | (uint32_t{color.g} << 8) | color.b;
}