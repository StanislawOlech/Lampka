#include <Adafruit_NeoPixel.h>

#include "f1_mode.hpp"
#include "sniffer_mode.hpp"
#include "daylight_mode.hpp"

constexpr uint8_t LED_PIN = 2;
constexpr uint8_t BUTTON_A_PIN = 0;
constexpr uint8_t BUTTON_B_PIN = 1;
constexpr uint16_t LED_COUNT = 30;
constexpr unsigned long BLINK_INTERVAL_MS = 500;

Adafruit_NeoPixel strip(LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800);

void setStripColor(uint32_t color) {
  for (uint16_t i = 0; i < LED_COUNT; ++i) {
    strip.setPixelColor(i, color);
  }
  strip.show();
}

void setup() {
  pinMode(BUTTON_A_PIN, INPUT_PULLUP);
  pinMode(BUTTON_B_PIN, INPUT_PULLUP);

  strip.begin();
  strip.clear();
  strip.show();
}

void loop() {
  static uint32_t activeColor = 0;
  static bool ledsOn = false;
  static unsigned long lastToggle = 0;

  const bool buttonAPressed = digitalRead(BUTTON_A_PIN) == LOW;
  const bool buttonBPressed = digitalRead(BUTTON_B_PIN) == LOW;

  uint32_t requestedColor = 0;
  if (buttonAPressed) {
    requestedColor = strip.Color(255, 0, 0);
  } else if (buttonBPressed) {
    requestedColor = strip.Color(0, 255, 0);
  }

  if (requestedColor == 0) {
    if (activeColor != 0 || ledsOn) {
      setStripColor(0);
      activeColor = 0;
      ledsOn = false;
    }
    return;
  }

  if (requestedColor != activeColor) {
    activeColor = requestedColor;
    ledsOn = true;
    lastToggle = millis();
    setStripColor(activeColor);
    return;
  }

  if (millis() - lastToggle >= BLINK_INTERVAL_MS) {
    lastToggle = millis();
    ledsOn = !ledsOn;
    setStripColor(ledsOn ? activeColor : 0);
  }
}
