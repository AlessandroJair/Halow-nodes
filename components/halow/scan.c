#include "scan.h"

static const char *TAG = "Scan";

void scan_rx_callback(const struct mmwlan_scan_result *result, void *arg) {
    (void)arg; // Unused parameter
    if(memcmp(result->ssid,SSID,SSID_LENGTH)==0){
        memcpy(MAC_ADDRESS.DESTINATION_MAC_ADDRESS,result->bssid,MAC_ADDRESS_LENGTH_BYTES);
        ESP_LOGI(TAG,"Gateway encontrado: %s", SSID);
        ESP_LOGI(TAG,"MAC: %02X:%02X:%02X:%02X:%02X:%02X",MAC_ADDRESS.DESTINATION_MAC_ADDRESS[0], MAC_ADDRESS.DESTINATION_MAC_ADDRESS[1],MAC_ADDRESS.DESTINATION_MAC_ADDRESS[2], MAC_ADDRESS.DESTINATION_MAC_ADDRESS[3],MAC_ADDRESS.DESTINATION_MAC_ADDRESS[4], MAC_ADDRESS.DESTINATION_MAC_ADDRESS[5]);
    }
    return ESP_OK;
}

void scan_full_scan_callback(enum mmwlan_scan_state state, void *arg) {
    (void)arg; // Unused parameter
    (void)state; // Unused parameter
    ESP_LOGI(TAG, "Full scan completed");
    return ESP_OK;
}

void status_handler(enum mmwlan_sta_state sta_state) {
    const char *sta_state_desc[] = {
        "DISABLED",
        "CONNECTING",
        "CONNECTED",
    };

    ESP_LOGI(TAG, "STA state changed to: %s", sta_state_desc[sta_state]);
    return ESP_OK;
}