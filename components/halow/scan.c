#include "scan.h"

static const char *TAG = "Scan";

esp_err_t scan_rx_callback(const struct mmwlan_scan_result *result, void *arg) {
    (void)arg; // Unused parameter
    char bssid_str[MAC_ADDRESS_LENGTH];
    snprintf(bssid_str, MAC_ADDRESS_LENGTH, "%02X:%02X:%02X:%02X:%02X:%02X",
             result->bssid[0], result->bssid[1], result->bssid[2],
             result->bssid[3], result->bssid[4], result->bssid[5]);
    ESP_LOGI(TAG, "Found device with BSSID: %s", bssid_str);
    return ESP_OK;
}

esp_err_t scan_full_scan_callback(enum mmwlan_scan_state state, void *arg) {
    (void)arg; // Unused parameter
    (void)state; // Unused parameter
    ESP_LOGI(TAG, "Full scan completed");
    return ESP_OK;
}