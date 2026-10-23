#include "scan.h"

static const char *TAG = "Scan";

esp_err_t scan_rx_callback(const struct mmwlan_scan_result *result, void *arg) {
    (void)arg; // Unused parameter
    char mac_str[MAC_ADDRESS_LENGTH];
    snprintf(mac_str, MAC_ADDRESS_LENGTH, "%02X:%02X:%02X:%02X:%02X:%02X",
             result->mac[0], result->mac[1], result->mac[2],
             result->mac[3], result->mac[4], result->mac[5]);
    ESP_LOGI(TAG, "Found device with MAC: %s", mac_str);
    return ESP_OK;
}

esp_err_t scan_full_scan_callback(enum mmwlan_scan_state state, void *arg) {
    (void)arg; // Unused parameter
    (void)state; // Unused parameter
    ESP_LOGI(TAG, "Full scan completed");
    return ESP_OK;
}