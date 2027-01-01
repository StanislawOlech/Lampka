#include "f1_mode.hpp"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <WebSocketsClient.h>

static constexpr size_t   MAX_CHANGES   = 128;

struct Change { uint32_t ms; char status; };
static Change changes[MAX_CHANGES];   // when each track status reached the lamp
static size_t changeCount = 0;
static uint32_t startMs = 0;          // when "Started" arrived (0 = not seen)
static SemaphoreHandle_t lock = nullptr;

static WebSocketsClient ws;
static bool connected = false;
static String lastSession;
static bool synced = false;
static uint32_t delayMs = 0;

static uint32_t lastDraw = 0;

static void addChange(char status) {
    if (changeCount && changes[changeCount - 1].status == status) return;
    if (changeCount == MAX_CHANGES) {
        memmove(changes, changes + 1, sizeof(Change) * --changeCount);
    }
    changes[changeCount++] = { millis(), status };
}

static void handleTopics(JsonVariant track, JsonVariant session) {
    xSemaphoreTake(lock, portMAX_DELAY);
    const char* s = session["Status"] | "";
    if (*s) {
        if (!strcmp(s, "Inactive")) {  // new session: forget the old one
            startMs = 0;
            changeCount = 0;
        }
        // Only a start we watched happen has a usable time
        if (!strcmp(s, "Started") && !startMs && lastSession.length() && lastSession != "Started")
            startMs = millis();
        lastSession = s;
    }
    const char* t = track["Status"] | "";
    if (*t) addChange(*t);
    xSemaphoreGive(lock);
}

static void handleMessage(const char* json, size_t len) {
    JsonDocument doc;
    if (deserializeJson(doc, json, len)) return;
    int type = doc["type"] | 0;
    if (type == 3) {  // snapshot sent after subscribing
        handleTopics(doc["result"]["TrackStatus"], doc["result"]["SessionStatus"]);
    } else if (type == 1) {  // live update: [topic, data, time]
        String topic = doc["arguments"][0] | "";
        JsonVariant data = doc["arguments"][1];
        if (topic == "TrackStatus") handleTopics(data, JsonVariant());
        if (topic == "SessionStatus") handleTopics(JsonVariant(), data);
    }
}

static void onEvent(WStype_t type, uint8_t* payload, size_t length) {
    if (type == WStype_CONNECTED) {
        connected = true;
        ws.sendTXT("{\"protocol\":\"json\",\"version\":1}\x1e");
        ws.sendTXT("{\"type\":1,\"invocationId\":\"0\",\"target\":\"Subscribe\","
                   "\"arguments\":[[\"TrackStatus\",\"SessionStatus\"]]}\x1e");
    } else if (type == WStype_DISCONNECTED) {
        connected = false;
    } else if (type == WStype_TEXT) {
        size_t from = 0;  // one frame can hold several records
        for (size_t i = 0; i < length; i++) {
            if (payload[i] != 0x1e) continue;
            handleMessage((const char*)payload + from, i - from);
            from = i + 1;
        }
    }
}

static String urlEncode(const String& s) {
    String out;
    for (char c : s) {
        if (isalnum((uint8_t)c)) out += c;
        else {
            char hex[4];
            snprintf(hex, sizeof(hex), "%%%02X", (uint8_t)c);
            out += hex;
        }
    }
    return out;
}

static bool openFeed() {
    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.begin(client, "https://livetiming.formula1.com/signalrcore/negotiate?negotiateVersion=1");
    const char* wanted[] = { "Set-Cookie" };
    http.collectHeaders(wanted, 1);
    int code = http.POST("");
    if (code != 200) {
        Serial.printf("negotiate HTTP %d\n", code);
        http.end();
        return false;
    }
    String cookies = http.header("Set-Cookie");
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, http.getString());
    http.end();
    if (err) return false;

    int a = cookies.indexOf("AWSALBCORS=");
    if (a >= 0) {
        int b = cookies.indexOf(';', a);
        String header = "Cookie: " + cookies.substring(a, b < 0 ? cookies.length() : b);
        ws.setExtraHeaders(header.c_str());
    }
    String url = "/signalrcore?id=" + urlEncode(doc["connectionToken"] | "");
    ws.onEvent(onEvent);
    ws.beginSSL("livetiming.formula1.com", 443, url.c_str(), "", "");
    return true;
}

static void feedTask(void*) {
    uint32_t lastTry = 0, lastPing = 0;
    bool opened = false;
    for (;;) {
        // each new connection needs a fresh token
        if (!connected && WiFi.status() == WL_CONNECTED && (!lastTry || millis() - lastTry > 15000)) {
            if (opened) ws.disconnect();
            opened = openFeed();
            lastTry = millis();
        }
        if (opened) ws.loop();
        if (connected && millis() - lastPing > 10000) {
            ws.sendTXT("{\"type\":6}\x1e");
            lastPing = millis();
        }
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

static uint32_t colorFor(char status) {
    switch (status) {
        case '2': return rgb_conv(255, 180, 0);   // yellow
        case '4': return rgb_conv(255, 80, 0);    // safety car
        case '5': return rgb_conv(255, 0, 0);     // red
        case '6':
        case '7': return rgb_conv(180, 0, 255);   // virtual safety car / ending
        default:  return rgb_conv(0, 255, 0);     // clear
    }
}

void colorful_waiting(Adafruit_NeoPixel* strip) {
    static uint32_t last_draw = 0;
    static int16_t led_index = 0;
    static int8_t step = 1;

    if (millis() - last_draw < 50) return;
    last_draw = millis();

    strip->clear();
    strip->setPixelColor(led_index, rgb_conv(255, 0, 0));
    strip->show();

    if (led_index + step < 0 || led_index + step >= LED_COUNT) step = -step;
    led_index += step;
}

void f1_mode_setup(Adafruit_NeoPixel* strip) {
    setStripColor(strip, rgb_conv(255, 0, 0));  // loading
    start_wifi();
    wifi_login();

    synced = false;
    if (!lock) {
        lock = xSemaphoreCreateMutex();
        xTaskCreate(feedTask, "f1feed", 12288, nullptr, 1, nullptr);
    }

    lastDraw = millis();
}

void f1_mode_loop(Adafruit_NeoPixel* strip, bool longPress) {
    static bool wasPressed = false;
    bool pressed = longPress && !wasPressed;
    wasPressed = longPress;

    xSemaphoreTake(lock, portMAX_DELAY);
    if (pressed && startMs) {  // TV delay = press time - feed start time
        int32_t d = (int32_t)(millis() - LONG_PRESS_DUR - startMs);
        delayMs = d > 0 ? d : 0;
        synced = true;
    }
    bool ready = changeCount > 0;
    char status = '1';
    uint32_t shownTime = millis() - delayMs;
    for (size_t i = 0; i < changeCount; i++) {
        if (i == 0 || (int32_t)(shownTime - changes[i].ms) >= 0) status = changes[i].status;
    }
    xSemaphoreGive(lock);

    if (ready && !synced) {
        colorful_waiting(strip);
    } else if (millis() - lastDraw >= 100) {
        lastDraw = millis();
        setStripColor(strip, ready ? colorFor(status) : rgb_conv(255, 0, 0));
    }
}