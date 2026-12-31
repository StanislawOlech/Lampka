#include "daylight_mode.hpp"

static struct {
    float dawn;
    float sunrise;
    float sunset;
    float dusk;
    bool checked = false;
} day;

constexpr unsigned long TIME_CHECK_INTERVAL_MS = 5 * 60 * 1000;
constexpr unsigned long DATA_RETRY_INTERVAL_MS = 30 * 1000;

static unsigned long last_time_check = 0;
static bool time_check_started = false;
static float current_hour = 0;
static bool current_hour_valid = false;
static unsigned long last_fetch_attempt = 0;
static bool fetch_attempt_started = false;

constexpr RGB DAWN_COLOR(35, 0, 90);
constexpr RGB SUNRISE_COLOR(255, 80, 15);

constexpr RGB MORNING_COLOR(0, 170, 220);
constexpr RGB DAY_COLOR(0, 80, 255);

constexpr RGB SUNSET_COLOR(255, 100, 0);
constexpr RGB DUSK_COLOR(80, 0, 100);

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

static bool parse_utc_hour(const char* timestamp, float* hour) {
    if (timestamp == nullptr || hour == nullptr) {
        return false;
    }

    const char* time_start = strchr(timestamp, 'T');
    int hours;
    int minutes;
    int seconds;
    if (time_start == nullptr ||
        sscanf(time_start + 1, "%d:%d:%d", &hours, &minutes, &seconds) != 3 ||
        hours < 0 || hours > 23 ||
        minutes < 0 || minutes > 59 ||
        seconds < 0 || seconds > 60) {
        return false;
    }

    *hour = hours + minutes / 60.0f + seconds / 3600.0f;
    return true;
}

static bool fetch_daylight_times(Adafruit_NeoPixel* strip) {
    if (WiFi.status() != WL_CONNECTED) {
        return false;
    }

    setStripColor(strip, rgb_conv(0, 0, 255));  // "Loading" indicator

    WiFiClientSecure client;
    client.useBuiltinCACertBundle();

    HTTPClient http;
    http.setTimeout(5000);
    const String url = "https://api.sunrise-sunset.org/json?lat="
        + String(LATITUDE, 5) + "&lng=" + String(LONGITUDE, 5)
        + "&date=today&formatted=0";
    if (!http.begin(client, url)) {
        return false;
    }

    const int response_code = http.GET();
    if (response_code != HTTP_CODE_OK) {
        http.end();
        return false;
    }

    const String response_body = http.getString();
    DynamicJsonDocument document(1024);
    const DeserializationError json_error = deserializeJson(document, response_body);
    http.end();
    if (json_error) {
        return false;
    }

    JsonObjectConst results = document["results"].as<JsonObjectConst>();
    float dawn;
    float sunrise;
    float sunset;
    float dusk;
    if (document["status"] != "OK" ||
        !parse_utc_hour(results["civil_twilight_begin"], &dawn) ||
        !parse_utc_hour(results["sunrise"], &sunrise) ||
        !parse_utc_hour(results["sunset"], &sunset) ||
        !parse_utc_hour(results["civil_twilight_end"], &dusk) ||
        !(dawn < sunrise && sunrise < sunset && sunset < dusk)) {
        return false;
    }

    day.dawn = dawn;
    day.sunrise = sunrise;
    day.sunset = sunset;
    day.dusk = dusk;
    day.checked = true;
    return true;
}

void daylight_mode_setup(Adafruit_NeoPixel* strip) {
    start_wifi();
    wifi_login();
    if (!day.checked) {
        setStripColor(strip, rgb_conv(0, 0, 255));  // "Loading" indicator
        configTzTime(TZ_INFO, "pool.ntp.org", "time.nist.gov");
    }
    fetch_attempt_started = true;
    last_fetch_attempt = millis();
    fetch_daylight_times(strip);
}

void daylight_mode_loop(Adafruit_NeoPixel* strip){
    maintain_wifi_connection();

    if (!day.checked) {
        if (WiFi.status() != WL_CONNECTED) {
            setStripColor(strip, rgb_conv(0, 0, 255));
            return;
        }

        if (!fetch_attempt_started ||
            millis() - last_fetch_attempt >= DATA_RETRY_INTERVAL_MS) {
            fetch_attempt_started = true;
            last_fetch_attempt = millis();
            fetch_daylight_times(strip);
        }

        if (!day.checked) {
            setStripColor(strip, rgb_conv(0, 0, 255));
            return;
        }
    }

    if (!time_check_started ||
        millis() - last_time_check >= TIME_CHECK_INTERVAL_MS) {
        time_check_started = true;
        last_time_check = millis();
        current_hour_valid = get_current_utc_hour(&current_hour);
    }

    if (!day.checked || !current_hour_valid) {
        strip->clear();
        strip->show();
        return;
    }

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