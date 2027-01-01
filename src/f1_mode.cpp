#include "f1_mode.hpp"

constexpr uint32_t F1_READ_PER_SEC = 2;
constexpr uint32_t F1_HISTORY_SIZE = 30;

static bool f1_fetch_attempt_started = false;
static unsigned long last_fetch_attempt = 0;

static uint8_t f1_flag_history[F1_READ_PER_SEC * F1_HISTORY_SIZE] = {0};
static bool f1_race_history[F1_READ_PER_SEC * F1_HISTORY_SIZE] = {0};

void colorful_waiting(Adafruit_NeoPixel* strip) {
    static uint32_t last_draw = 0;
    uint32_t now = millis();
    static int16_t led_index = 0;
    static bool direction = false;

    if (now - last_draw >= 50) {
        last_draw = now;

        strip->clear();
        strip->setPixelColor(led_index, rgb_conv(255, 0, 0));
        strip->show();

        direction = (led_index == 0 || led_index == LED_COUNT - 1) ? !direction : direction;

        led_index += direction ? 1 : -1;
    }
}

void f1_mode_setup(Adafruit_NeoPixel* strip){
    start_wifi();
    wifi_login();

    f1_fetch_attempt_started = true;
    last_fetch_attempt = millis();

    setStripColor(strip, rgb_conv(255, 0, 0));  // "Loading" indicator - may be ommited later
}

void f1_mode_loop(Adafruit_NeoPixel* strip, bool longPress){
    // Fetching the data - the lamp should stay red if not connected or not fethched yet
    // It should record the data in the history arrays - both flags and race (if started)
    
    // if the data is available, display it waiting for the long press
    colorful_waiting(strip);

    // When the button is long pressed, start displaying the f1 flag with acomodation that the button is pressed at the race start - so the time delay is taken into account
}