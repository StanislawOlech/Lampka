#pragma once

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

#include "helper.hpp"
#include "secrets.hpp"
#include "c_wifi_con.hpp"

void daylight_mode_setup(Adafruit_NeoPixel* strip);

void daylight_mode_loop(Adafruit_NeoPixel* strip);
