#include <Adafruit_NeoPixel.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>

#include "helper.hpp"
#include "f1_mode.hpp"
#include "sniffer_mode.hpp"
#include "daylight_mode.hpp"

Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

bool lastRawPWRState = false;
bool stablePWRState  = false;
unsigned long lastPWRDebounceT = 0;

bool lastRawModeState = false;
bool stableModeState  = false;
unsigned long lastModeDebounceT = 0;

unsigned long modePressStart = 0;
bool modeLongPressHandled = false;

RTC_DATA_ATTR LampMode currentMode = LampMode::DAYLIGHT;


void waitForButtonRelease() {

    unsigned long releaseTime = 0;

    while (true) {

        if (digitalRead(BUTTON_PWR) == HIGH) {

            if (releaseTime == 0) {
                releaseTime = millis();
            }

            if (millis() - releaseTime >= DEBOUNCE_MS) {
                return;
            }

        } else {
            releaseTime = 0;
        }

        delay(5);
    }
}

[[noreturn]] void enterDeepSleep() {
    setStripColor(&strip, 0);
    waitForButtonRelease();

    const gpio_num_t wakePin = static_cast<gpio_num_t>(BUTTON_PWR);
    rtc_gpio_pulldown_dis(wakePin);
    rtc_gpio_pullup_en(wakePin);

    esp_sleep_enable_ext1_wakeup(1ULL << BUTTON_PWR, ESP_EXT1_WAKEUP_ANY_LOW);
    esp_deep_sleep_start();

    while (true) {}
}

void setup() {
    pinMode(BUTTON_PWR, INPUT_PULLUP);
    pinMode(BUTTON_MODE,  INPUT_PULLUP);

    strip.begin();
    strip.clear();
    strip.show();

    esp_sleep_wakeup_cause_t wakeupReason =
        esp_sleep_get_wakeup_cause();

    if (wakeupReason != ESP_SLEEP_WAKEUP_EXT1 &&
        digitalRead(BUTTON_PWR) == HIGH) {

        enterDeepSleep();
    }

    // Wait until the wake-up button is released.
    waitForButtonRelease();

    lastRawPWRState = digitalRead(BUTTON_PWR) == LOW;
    stablePWRState = lastRawPWRState;
    lastPWRDebounceT = millis();

    lastRawModeState = false;
    stableModeState  = false;
    lastModeDebounceT = millis();

    daylight_mode_setup(&strip);
    sniffer_mode_setup(&strip);
}

void loop() {
    bool currentPWRState = digitalRead(BUTTON_PWR) == LOW;

    if (currentPWRState != lastRawPWRState) {
        lastRawPWRState = currentPWRState;
        lastPWRDebounceT = millis();
    }

    // Debouncing
    if (millis() - lastPWRDebounceT >= DEBOUNCE_MS) {

        if (currentPWRState != stablePWRState) {

            stablePWRState = currentPWRState;

            if (stablePWRState) {
                enterDeepSleep();
            }
        }
    }


    // Mode
    bool currentModeState = digitalRead(BUTTON_MODE) == LOW;

    if (currentModeState != lastRawModeState) {
        lastRawModeState = currentModeState;
        lastModeDebounceT = millis();
    }

    // Debouncing
    if (millis() - lastModeDebounceT >= DEBOUNCE_MS) {

        if (currentModeState != stableModeState) {

            stableModeState = currentModeState;

            if (stableModeState) {
                modePressStart = millis();
                modeLongPressHandled = false;
            }

            else {
                if (!modeLongPressHandled) {
                    currentMode = static_cast<LampMode>((static_cast<uint8_t>(currentMode) + 1) % 3);
                }
            }
        }
    }

    // Long press logic
    bool longPress = false;

    if (stableModeState && !modeLongPressHandled &&
        millis() - modePressStart >= LONG_PRESS_DUR) {

        longPress = true;
        modeLongPressHandled = true;
    }


    switch (currentMode) {
        case LampMode::DAYLIGHT:
            daylight_mode_loop(&strip);
            break;
        case LampMode::SNIFFER:
            sniffer_mode_loop(&strip);
            break;
        case LampMode::F1:
            // setStripColor(&strip, rgb_conv(255, 0, 0));
            f1_mode_loop(&strip, longPress);
            break;
    }
}
