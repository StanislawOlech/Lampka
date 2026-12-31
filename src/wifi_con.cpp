#pragma once

#include <time.h>
#include <WiFi.h>

#include "secrets.hpp"

constexpr unsigned long WIFI_RETRY_INTERVAL_MS = 30000;

unsigned long last_wifi_attempt = 0;
bool wifi_configured = false;

void start_wifi() {
    if (WIFI_SSID[0] == '\0') {
        return;
    }

    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    last_wifi_attempt = millis();
    wifi_configured = true;
}

void maintain_wifi_connection() {
    if (!wifi_configured || WiFi.status() == WL_CONNECTED) {
        return;
    }

    if (millis() - last_wifi_attempt >= WIFI_RETRY_INTERVAL_MS) {
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        last_wifi_attempt = millis();
    }
}

bool get_current_utc_hour(float* current_hour) {
    if (current_hour == nullptr) {
        return false;
    }

    struct tm local_time;
    if (!getLocalTime(&local_time, 0)) {
        return false;
    }

    const time_t now = time(nullptr);
    struct tm utc_time;
    if (gmtime_r(&now, &utc_time) == nullptr) {
        return false;
    }

    *current_hour = utc_time.tm_hour
        + utc_time.tm_min / 60.0f
        + utc_time.tm_sec / 3600.0f;
    return true;
}