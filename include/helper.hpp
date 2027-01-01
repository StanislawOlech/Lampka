#pragma once

#include <Adafruit_NeoPixel.h>

constexpr uint8_t LED_PIN = 2;
constexpr uint8_t BUTTON_PWR  = 1;
constexpr uint8_t BUTTON_MODE = 0;
constexpr uint16_t LED_COUNT = 30;
constexpr unsigned long BLINK_INTERVAL_MS = 500;
constexpr unsigned long DEBOUNCE_MS = 40;
constexpr unsigned long LONG_PRESS_DUR = 1000;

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

static uint8_t lerp_channel(uint8_t a, uint8_t b, uint16_t i, uint16_t steps) {
    const int32_t delta = static_cast<int32_t>(b) - a;
    const int32_t half  = delta >= 0 ? steps / 2 : -(steps / 2);
    return static_cast<uint8_t>(a + (delta * i + half) / steps);
}

static uint32_t lerp_color(RGB from, RGB to, uint16_t i, uint16_t steps) {
    if (steps == 0) return rgb_conv(from);
    const uint8_t r = lerp_channel(from.r, to.r, i, steps);
    const uint8_t g = lerp_channel(from.g, to.g, i, steps);
    const uint8_t b = lerp_channel(from.b, to.b, i, steps);
    return rgb_conv(r, g, b);
}