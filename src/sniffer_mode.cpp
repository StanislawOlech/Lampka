#include "sniffer_mode.hpp"

portMUX_TYPE pps_mux = portMUX_INITIALIZER_UNLOCKED;

volatile uint32_t pps[READ_PER_SEC * NUM_SEC_AVG] = {0};
volatile uint32_t total_pps = 0;
volatile uint8_t  current_ch = 1;
volatile uint32_t curr_ind = 0;
volatile uint32_t peak = 0;
volatile uint32_t avg_pps = 0;

void IRAM_ATTR sniffer_cb(void* buf, wifi_promiscuous_pkt_type_t type) {
    if (!buf) return;

    portENTER_CRITICAL_ISR(&pps_mux);
    total_pps++;
    portEXIT_CRITICAL_ISR(&pps_mux);
}

void start_sniffer() {
    WiFi.mode(WIFI_STA);
    wifi_promiscuous_filter_t filter = {
        .filter_mask = WIFI_PROMIS_FILTER_MASK_MGMT | WIFI_PROMIS_FILTER_MASK_DATA
    };
    esp_wifi_set_promiscuous_filter(&filter);
    esp_wifi_set_promiscuous_rx_cb(&sniffer_cb);
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_channel(current_ch, WIFI_SECOND_CHAN_NONE);
}

void sniffer_mode_setup(Adafruit_NeoPixel* strip){
    start_sniffer();
    strip->clear();
    strip->show();
}

void sniffer_mode_loop(Adafruit_NeoPixel* strip){
    static uint32_t last_hop = 0;
    static uint32_t last_draw = 0;
    uint32_t now = millis();

    // Hop channels every 200 ms
    if (now - last_hop >= 200) {
        last_hop = now;
        current_ch = (current_ch % MAX_CH) + 1;
        esp_wifi_set_channel(current_ch, WIFI_SECOND_CHAN_NONE);
    }

    if (now - last_draw >= 1000 / READ_PER_SEC) {
        last_draw = now;

        portENTER_CRITICAL(&pps_mux);
        const uint32_t packets = total_pps;
        total_pps = 0;
        portEXIT_CRITICAL(&pps_mux);

        pps[curr_ind] = packets * READ_PER_SEC;

        curr_ind = (curr_ind + 1) % (READ_PER_SEC * NUM_SEC_AVG);

        uint32_t sum = 0;
        for (uint32_t value : pps) {
            sum += value;
        }

        avg_pps = sum / (READ_PER_SEC * NUM_SEC_AVG);
        peak = max(peak, avg_pps);
    }

    uint16_t lit = peak ? min((uint32_t)LED_COUNT, LED_COUNT * avg_pps / peak) : 0;

    strip->clear();

    for (uint16_t i = 0; i < lit; i++) {
        strip->setPixelColor(i, lerp_color(RGB{0, 255, 0}, RGB{255, 0, 0}, i, LED_COUNT));
    }

    strip->show();
}
