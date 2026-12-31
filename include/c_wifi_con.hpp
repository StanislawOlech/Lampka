#pragma once

#include <time.h>
#include <WiFi.h>

#include "secrets.hpp"

void start_wifi();

void wifi_login();

void maintain_wifi_connection();

bool get_current_utc_hour(float* current_hour);