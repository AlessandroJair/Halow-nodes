#include "scan.h"

static const char *TAG = "Scan";

volatile bool scan_completed = false;
volatile bool gateway_found = false;

void scan_rx_callback(const struct mmwlan_scan_result *result, void *arg) {
    (void)arg; // Unused parameter
    if(result->ssid_len==HALOW_SSID_LENGTH){
        if(memcmp(result->ssid,HALOW_SSID,HALOW_SSID_LENGTH)==0){
            memcpy(MAC_ADDRESS.DESTINATION_MAC_ADDRESS,result->bssid,MAC_ADDRESS_LENGTH_BYTES);
            ESP_LOGI(TAG,"Gateway encontrado: %s", HALOW_SSID);
            ESP_LOGI(TAG,"MAC: %02X:%02X:%02X:%02X:%02X:%02X",MAC_ADDRESS.DESTINATION_MAC_ADDRESS[0], MAC_ADDRESS.DESTINATION_MAC_ADDRESS[1],MAC_ADDRESS.DESTINATION_MAC_ADDRESS[2], MAC_ADDRESS.DESTINATION_MAC_ADDRESS[3],MAC_ADDRESS.DESTINATION_MAC_ADDRESS[4], MAC_ADDRESS.DESTINATION_MAC_ADDRESS[5]);
            gateway_found = true;
        }
    }
}

void scan_full_scan_callback(enum mmwlan_scan_state state, void *arg) {
    (void)arg; // Unused parameter
    if(state==MMWLAN_SCAN_SUCCESSFUL){
        ESP_LOGI(TAG, "Full scan completed");
        scan_completed = true;
    }else{
        ESP_LOGW(TAG, "Scan ended with state %d", state);
    }
    mmosal_semb_give(scan_done_semaphore);
}