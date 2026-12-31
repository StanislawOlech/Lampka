#include "daylight_mode.hpp"
#include <math.h>

static struct {
    float dawn;
    float sunrise;
    float sunset;
    float dusk;
    bool checked = false;
} day;


constexpr RGB DAWN_COLOR(35, 0, 90);
constexpr RGB SUNRISE_COLOR(255, 80, 15);

constexpr RGB MORNING_COLOR(0, 170, 220);
constexpr RGB DAY_COLOR(0, 80, 255);

constexpr RGB SUNSET_COLOR(255, 100, 0);
constexpr RGB DUSK_COLOR(80, 0, 100);


static void check_day_times() {
    day = { 6.0f, 7.0f, 19.0f, 20.0f, true };  // Placeholder
    delay(2000);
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

static void draw_gradient(Adafruit_NeoPixel* strip, uint16_t start, uint16_t end,
                          RGB from, RGB to, uint16_t lit) {
    for (uint16_t p = start; p < end && p < lit; ++p) {
        strip->setPixelColor(p, lerp_color(from, to, p - start, end - start - 1));
    }
}

void daylight_mode_setup(Adafruit_NeoPixel* strip) {
    if (!day.checked) {
        setStripColor(strip, rgb_conv(0, 0, 255));  // "Loading" indicator
        check_day_times();
    }
    setStripColor(strip, rgb_conv(0, 0, 0));
}

void daylight_mode_loop(Adafruit_NeoPixel* strip){
    if(!day.checked) {
        check_day_times();
    }

    const float current_hour = 12.0f;  // Placeholder for actual time retrieval
    const float day_duration = day.dusk - day.dawn;

    const uint16_t sunrise_end  = lroundf(LED_COUNT * (day.sunrise - day.dawn) / day_duration);
    const uint16_t sunset_start = lroundf(LED_COUNT * (day.sunset  - day.dawn) / day_duration);

    uint16_t lit = 0;
    if (current_hour >= day.dawn && current_hour < day.dusk) {
        lit = static_cast<uint16_t>(LED_COUNT * (current_hour - day.dawn) / day_duration) + 1;
    }

    strip->clear();
    draw_gradient(strip, 0,            sunrise_end,  DAWN_COLOR,    SUNRISE_COLOR, lit);
    draw_gradient(strip, sunrise_end,  sunset_start, MORNING_COLOR, DAY_COLOR,     lit);
    draw_gradient(strip, sunset_start, LED_COUNT,    SUNSET_COLOR,  DUSK_COLOR,    lit);
    strip->show();
}