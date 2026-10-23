#include "halow_transport.h"

static const char *TAG = "HaLOW Transport";

esp_err_t halow_transport_init() {
    enum mmwlan_status status;
    struct mmwlan_version version;
    const struct mmwlan_s1g_channel_list* channel_list;

    mmhal_init();
    mmwlan_init();

    channel_list = mmwlan_lookup_regulatory_domain(get_regulatory_db(), COUNTRY_CODE); 
    status = mmwlan_set_channel_list(channel_list);

    if(status != MMWLAN_SUCCESS) {
        ESP_LOGE(TAG, "Failed to set country code %s", channel_list->country_code);
        MMOSAL_ASSERT(false);
        return ESP_FAIL;
    }

    struct mmwlan_boot_args bootargs = MMWLAN_BOOT_ARGS_INIT;
    status = mmwlan_boot(&bootargs);

    if(status != MMWLAN_SUCCESS) {
        ESP_LOGE(TAG, "Failed to boot the transceiver");
        MMOSAL_ASSERT(false);
        return ESP_FAIL;
    }

    status = mmwlan_get_version(&version);

    if(status != MMWLAN_SUCCESS) {
        ESP_LOGE(TAG, "Failed to get version");
        MMOSAL_ASSERT(false);
        return ESP_FAIL;
    }

    struct mmwlan_scan_req scan_req = MMWLAN_SCAN_REQ_INIT;
    scan_req.scan_rx_cb = scan_rx_callback;
    scan_req.scan_complete_cb = scan_full_scan_callback;
    status = mmwlan_scan_request(&scan_req);
    if(status != MMWLAN_SUCCESS) {
        ESP_LOGE(TAG, "Failed to initiate scan");
        MMOSAL_ASSERT(false);
        return ESP_FAIL;
    }else{
        ESP_LOGI(TAG, "Scan initiated successfully");
        MMOSAL_ASSERT(true);
    }
    return ESP_OK;
}

esp_err_t connect_halow_device() {
    struct mmosal_semb *link_up_semaphore;

    link_up_semaphore = mmosal_semb_create("link_up_semaphore");
    if (link_up_semaphore == NULL) {
        ESP_LOGE(TAG, "Failed to create semaphore");
        MMOSAL_ASSERT(false);
        return ESP_FAIL;
    }
    

    return ESP_OK;
}