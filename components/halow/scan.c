#include "scan.h"

static const char *TAG = "Scan";

bool scan_completed = false;
void scan_rx_callback(const struct mmwlan_scan_result *result, void *arg) {
    (void)arg; // Unused parameter
    if(memcmp(result->ssid,HALOW_SSID,HALOW_SSID_LENGTH)==0){
        scan_completed = true;
        memcpy(MAC_ADDRESS.DESTINATION_MAC_ADDRESS,result->bssid,MAC_ADDRESS_LENGTH_BYTES);
        ESP_LOGI(TAG,"Gateway encontrado: %s", HALOW_SSID);
        ESP_LOGI(TAG,"MAC: %02X:%02X:%02X:%02X:%02X:%02X",MAC_ADDRESS.DESTINATION_MAC_ADDRESS[0], MAC_ADDRESS.DESTINATION_MAC_ADDRESS[1],MAC_ADDRESS.DESTINATION_MAC_ADDRESS[2], MAC_ADDRESS.DESTINATION_MAC_ADDRESS[3],MAC_ADDRESS.DESTINATION_MAC_ADDRESS[4], MAC_ADDRESS.DESTINATION_MAC_ADDRESS[5]);
        bool ok = mmosal_semb_give(scan_done_semaphore);
        if(ok!=true){
            ESP_LOGI(TAG, "Failed to give scan_done_semaphore");
            scan_completed = false;
        }
    }
}

void scan_full_scan_callback(enum mmwlan_scan_state state, void *arg) {
    (void)arg; // Unused parameter
    (void)state; // Unused parameter
    ESP_LOGI(TAG, "Full scan completed");
}