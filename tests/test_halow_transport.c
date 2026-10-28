#include <assert.h>
#include "test_halow_transport.h"

static const char *TAG = "TEST_HALOW";

_Static_assert(BURST_N <= (1 << 13), "seq must fit in the 13-bit ID field");

static void put_bits(uint8_t *buf, size_t *pos, uint64_t value, unsigned nbits){
    for(int i = nbits - 1; i >= 0; i--, (*pos)++){
        if((value >> i) & 1){
            buf[*pos / 8] |= 0x80 >> (*pos % 8);
        }
    }
}

static void build_test_event(uint8_t *p, uint16_t seq, uint16_t test_id){
    int64_t now_us = esp_timer_get_time();
    size_t pos = 0;
    memset(p, 0, PAYLOAD_LENGTH);
    put_bits(p, &pos, seq, 13);
    put_bits(p, &pos, test_id, 14);
    put_bits(p, &pos, BURST_N, 16);
    put_bits(p, &pos, (uint64_t)(now_us / 1000), 26);
    put_bits(p, &pos, (uint64_t)now_us, 64);
    put_bits(p, &pos, 0, 16);
}

static void self_check(void){
    uint8_t p[PAYLOAD_LENGTH];
    build_test_event(p, 0x1ABC, 0x2BCD);
    assert((((uint16_t)p[0] << 5) | (p[1] >> 3)) == 0x1ABC);
    assert(((((uint32_t)p[1] & 0x07) << 11) | ((uint32_t)p[2] << 3) | (p[3] >> 5)) == 0x2BCD);
}

static void rc_totals(uint64_t *sent, uint64_t *success){
    *sent = 0;
    *success = 0;
    struct mmwlan_rc_stats *stats = mmwlan_get_rc_stats();
    if(stats == NULL) return;
    for(uint32_t i = 0; i < stats->n_entries; i++){
        *sent += stats->total_sent[i];
        *success += stats->total_success[i];
    }
    mmwlan_free_rc_stats(stats);
}

static void run_burst(uint16_t test_id){
    uint8_t package[PAYLOAD_LENGTH];
    uint32_t tx_ok = 0, tx_fail = 0, link_down = 0;
    uint64_t sent_before, success_before, sent_after, success_after;

    rc_totals(&sent_before, &success_before);
    int32_t rssi_start = mmwlan_get_rssi();

    for (uint16_t seq = 0; seq < BURST_N; seq++) {
        if (!halow_transport_is_link_up()) {
            link_down++;
            vTaskDelay(pdMS_TO_TICKS(BURST_PERIOD_MS));
            continue;
        }
        build_test_event(package, seq, test_id);
        if(halow_transport_send_payload(package, sizeof(package)) == ESP_OK){
            tx_ok++;
        }else{
            tx_fail++;
        }
        vTaskDelay(pdMS_TO_TICKS(BURST_PERIOD_MS));
    }

    rc_totals(&sent_after, &success_after);

    uint64_t phy_sent = sent_after >= sent_before ? sent_after - sent_before : 0;
    uint64_t phy_ok = success_after >= success_before ? success_after - success_before : 0;

    ESP_LOGI(TAG, "test_id=%u sent=%d tx_ok=%lu tx_fail=%lu link_down=%lu "
                  "rssi_start=%ld rssi_end=%ld phy_tx=%llu phy_ok=%llu (%.1f%%)",
             test_id, BURST_N, (unsigned long)tx_ok, (unsigned long)tx_fail,
             (unsigned long)link_down, (long)rssi_start, (long)mmwlan_get_rssi(),
             (unsigned long long)phy_sent, (unsigned long long)phy_ok,
             phy_sent ? 100.0 * phy_ok / phy_sent : 0.0);
}

void halow_test_function(void){
    self_check();
    ESP_ERROR_CHECK(halow_transport_init());
    while(halow_transport_scan() != ESP_OK){
        ESP_LOGW(TAG, "Gateway not found, retrying scan");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    wait_for_reconnection();

    gpio_set_direction(BUTTON_GPIO, GPIO_MODE_INPUT);
    gpio_pullup_en(BUTTON_GPIO);

    uint16_t test_id = 0;
    int prev = 1;
    ESP_LOGI(TAG, "Ready: press the button to send a burst of %d packets", BURST_N);

    while(1){
        if (!halow_transport_is_link_up()) wait_for_reconnection();
        int now = gpio_get_level(BUTTON_GPIO);
        if(prev == 1 && now == 0){
            test_id++;
            ESP_LOGI(TAG, "Burst %u started", test_id);
            run_burst(test_id);
        }
        prev = now;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
