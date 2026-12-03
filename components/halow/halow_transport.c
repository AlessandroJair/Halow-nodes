#include "halow_transport.h"

static const char *TAG = "HaLOW Transport";

struct mmosal_semb *link_up_semaphore;
struct mmosal_semb *scan_done_semaphore;
struct mmosal_semb *gateway_connected_semaphore;

static esp_pm_lock_handle_t tx_lock;
static unsigned tx_retries = 0;

struct mac_address MAC_ADDRESS = {
    .OWN_MAC_ADDRESS = {0},
    .DESTINATION_MAC_ADDRESS = {0}
};

QueueHandle_t cmd_queue_event;

_Static_assert(sizeof(HALOW_SSID) - 1 <= sizeof(((struct mmwlan_sta_args *)0)->ssid),
               "CONFIG_HALOW_SSID is too long");
_Static_assert(sizeof(PASSPHRASE) - 1 < sizeof(((struct mmwlan_sta_args *)0)->passphrase),
               "CONFIG_HALOW_PASSWORD is too long");
_Static_assert(sizeof(PASSPHRASE) > 1,
               "CONFIG_HALOW_PASSWORD is empty: set it in menuconfig (HaLow Node Configuration)");

static void rx_handler(uint8_t *header, unsigned header_len,
                       uint8_t *payload, unsigned payload_len,
                       void *arg){
    if(header_len < PACKET_HEADER_SIZE || payload_len < PAYLOAD_COMMAND_LENGTH) return;
    if (memcmp(&header[6], MAC_ADDRESS.DESTINATION_MAC_ADDRESS, 6) != 0) return;
    if (memcmp(&header[12], ETHERTYPE, 2) != 0) return;
    
    node_cmd_t cmd = {0};
    memcpy(&cmd.payload,payload,PAYLOAD_COMMAND_LENGTH);
    xQueueSend(cmd_queue_event, &cmd, 0);
}

static esp_err_t package_data(const uint8_t *data, size_t length, uint8_t *packaged_data, size_t packaged_length) {
    if (data == NULL || packaged_data == NULL) {
        ESP_LOGE(TAG, "Invalid data or packaged_data pointer");
        return ESP_ERR_INVALID_ARG;
    }
    if(length > PAYLOAD_LENGTH || packaged_length < PACKET_LENGTH) {
        ESP_LOGE(TAG, "Invalid length or packaged_length");
        return ESP_ERR_INVALID_SIZE;
    }
    if(packaged_length - PACKET_HEADER_SIZE < length){
        ESP_LOGE(TAG, "Invalid length of data");
        return ESP_ERR_INVALID_SIZE;
    }
    memcpy(&packaged_data[0], MAC_ADDRESS.DESTINATION_MAC_ADDRESS, MAC_ADDRESS_LENGTH_BYTES);
    memcpy(&packaged_data[MAC_ADDRESS_LENGTH_BYTES], MAC_ADDRESS.OWN_MAC_ADDRESS, MAC_ADDRESS_LENGTH_BYTES);
    memcpy(&packaged_data[MAC_ADDRESS_LENGTH_BYTES*2], ETHERTYPE, sizeof(ETHERTYPE));

    memcpy(&packaged_data[PACKET_HEADER_SIZE], data, length);
    return ESP_OK;
}

esp_err_t halow_transport_init(void) {
    enum mmwlan_status status;
    struct mmwlan_version version;
    const struct mmwlan_s1g_channel_list* channel_list;

    mmhal_init();
    mmwlan_init();

    cmd_queue_event = xQueueCreate(CMD_EVENT_QUEUE_LEN, sizeof(node_cmd_t));
    if (cmd_queue_event == NULL) {
        ESP_LOGE(TAG, "Failed to create command queue");
        return ESP_ERR_NO_MEM;
    }

    if (esp_pm_lock_create(ESP_PM_NO_LIGHT_SLEEP, 0, "halow_tx", &tx_lock) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to create PM lock");
        return ESP_FAIL;
    }

    channel_list = mmwlan_lookup_regulatory_domain(get_regulatory_db(), COUNTRY_CODE);
    if(channel_list == NULL) {
        ESP_LOGE(TAG, "Country code %s not found in regulatory database", COUNTRY_CODE);
        return ESP_ERR_NOT_FOUND;
    }
    status = mmwlan_set_channel_list(channel_list);

    if(status != MMWLAN_SUCCESS) {
        ESP_LOGE(TAG, "Failed to set country code %s", COUNTRY_CODE);
        return ESP_FAIL;
    }

    scan_done_semaphore = mmosal_semb_create("scan_done_semaphore");
    if (scan_done_semaphore == NULL) {
        ESP_LOGE(TAG, "Failed to create scan semaphore");
        return ESP_FAIL;
    }

    link_up_semaphore = mmosal_semb_create("link_up_semaphore");
    if (link_up_semaphore == NULL) {
        ESP_LOGE(TAG, "Failed to create semaphore");
        return ESP_FAIL;
    }

    gateway_connected_semaphore = mmosal_semb_create("gateway_connected_semaphore");
    if (gateway_connected_semaphore == NULL) {
        ESP_LOGE(TAG, "Failed to create connect gateaway semaphore");
        return ESP_FAIL;
    }
    status = mmwlan_register_link_state_cb(link_state_change_hanndler, link_up_semaphore);

    if(status!=MMWLAN_SUCCESS){
        ESP_LOGE(TAG, "Failed to register link callback state");
        return ESP_FAIL;
    }
    
    struct mmwlan_boot_args bootargs = MMWLAN_BOOT_ARGS_INIT;
    status = mmwlan_boot(&bootargs);
    if(status != MMWLAN_SUCCESS) {
        ESP_LOGE(TAG, "Failed to boot the transceiver");
        return ESP_FAIL;
    }

    mmwlan_set_power_save_mode(MMWLAN_PS_ENABLED);
    mmwlan_set_health_check_interval(0,0); //Disable health check

    status = mmwlan_get_version(&version);

    if(status != MMWLAN_SUCCESS) {
        ESP_LOGE(TAG, "Failed to get version");
        return ESP_FAIL;
    }

    status = mmwlan_get_mac_addr(MAC_ADDRESS.OWN_MAC_ADDRESS);

    if(status != MMWLAN_SUCCESS) {
        ESP_LOGE(TAG, "Failed to get MAC address");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Own MAC address %02X:%02X:%02X:%02X:%02X:%02X",
             MAC_ADDRESS.OWN_MAC_ADDRESS[0], MAC_ADDRESS.OWN_MAC_ADDRESS[1],
             MAC_ADDRESS.OWN_MAC_ADDRESS[2], MAC_ADDRESS.OWN_MAC_ADDRESS[3],
             MAC_ADDRESS.OWN_MAC_ADDRESS[4], MAC_ADDRESS.OWN_MAC_ADDRESS[5]);

    status = mmwlan_register_rx_cb(rx_handler, NULL);
    if(status != MMWLAN_SUCCESS){
        ESP_LOGE(TAG, "Failed to register callback");
        return ESP_FAIL;
    }

    return ESP_OK;
}

esp_err_t halow_transport_scan(void) {
    enum mmwlan_status status;
    bool ok;

    struct mmwlan_scan_req scan_req = MMWLAN_SCAN_REQ_INIT;
    scan_req.scan_rx_cb = scan_rx_callback;
    scan_req.scan_complete_cb = scan_full_scan_callback;

    ok = false;
    for(int i = 0; i<ATTEMPS; i++){
        ESP_LOGI(TAG, "Attemp: %d", i + 1);
        scan_completed = false;
        status = mmwlan_scan_request(&scan_req);
        if(status != MMWLAN_SUCCESS){
            continue;
        }
        ESP_LOGI(TAG, "Waiting for scan to finish...");
        ok = mmosal_semb_wait(scan_done_semaphore, MAX_TIME_LINK);
        if(status == MMWLAN_SUCCESS && scan_completed == true && ok == true && gateway_found == true){
            break;
        }
    }
    
    if(status != MMWLAN_SUCCESS) {
        ESP_LOGE(TAG, "Failed to initiate scan");
        return ESP_FAIL;
    }
    
    if(ok == false){
        ESP_LOGE(TAG, "Time limit exceeded");
        return ESP_ERR_TIMEOUT;
    }

    if(scan_completed == false){
        ESP_LOGE(TAG, "Scan failed");
        return ESP_FAIL;
    }

    if(gateway_found == false){
        ESP_LOGE(TAG, "Gateaway not found");
        return ESP_ERR_NOT_FOUND;
    }

    ESP_LOGI(TAG, "Scan initiated successfully");
    
    return ESP_OK;
}

esp_err_t connect_halow_device(void) {
    enum mmwlan_status status;
    bool ok_link;
    bool ok_gateway;

    struct mmwlan_sta_args sta_args = MMWLAN_STA_ARGS_INIT;
    sta_args.ssid_len = HALOW_SSID_LENGTH;
    memcpy(sta_args.ssid, HALOW_SSID, sta_args.ssid_len);

    sta_args.passphrase_len = strlen(PASSPHRASE);
    memcpy(sta_args.passphrase, PASSPHRASE, sta_args.passphrase_len);

    sta_args.security_type = MMWLAN_SAE;
    
    for(int i = 0; i<ATTEMPS; i++){
        mmosal_semb_wait(link_up_semaphore, 0);
        mmosal_semb_wait(gateway_connected_semaphore, 0);
        status = mmwlan_sta_enable(&sta_args, status_handler);
        if(status != MMWLAN_SUCCESS){
            continue;
        }
        ESP_LOGI(TAG, "Waiting to connect %s", HALOW_SSID);
        ok_link = mmosal_semb_wait(link_up_semaphore, MAX_TIME_LINK);
        ok_gateway = ok_link && mmosal_semb_wait(gateway_connected_semaphore, MAX_TIME_LINK);
        if(status == MMWLAN_SUCCESS && gateway_connected == true && link_is_up == true && ok_link == true && ok_gateway == true){
            break;
        }
    }

    if (status != MMWLAN_SUCCESS) {
        ESP_LOGE(TAG, "Failed to enable STA mode");
        return ESP_FAIL;
    }

    if(link_is_up==false || ok_link == false){
        ESP_LOGE(TAG, "Time limit exceeded");
        return ESP_ERR_TIMEOUT;
    }

    if(gateway_connected==false || ok_gateway == false){
        ESP_LOGE(TAG, "Time limit exceeded");
        return ESP_ERR_TIMEOUT;
    }

    return ESP_OK;
}

esp_err_t halow_transport_send(void) {
    esp_err_t err;
    uint8_t packaged_data[PACKET_LENGTH];
    enum mmwlan_status status;
    fpga_event_t event;

    if(xQueuePeek(fpga_event_queue,&event,pdMS_TO_TICKS(MAX_TIME_QUEUE_WAIT)) != pdPASS){
        return ESP_ERR_TIMEOUT;
    }

    if(!halow_transport_is_link_up()){
        ESP_LOGW(TAG, "TX cancelado: enlace HaLow caído");
        tx_retries = 0;
        return ESP_ERR_INVALID_STATE;
    }

    memset(packaged_data, 0, PACKET_LENGTH);
    err = package_data(event.data, sizeof(event.data), packaged_data, PACKET_LENGTH);
    if(err!=ESP_OK){
        ESP_LOGE(TAG, "Failed packaging, event dropped");
        xQueueReceive(fpga_event_queue, &event, 0);
        return ESP_FAIL;
    }

    esp_pm_lock_acquire(tx_lock);
    status = mmwlan_tx(packaged_data, PACKET_LENGTH);
    esp_pm_lock_release(tx_lock);
    if (status != MMWLAN_SUCCESS) {
        if (++tx_retries < MAX_TX_RETRIES) {
            ESP_LOGE(TAG, "Failed to send data, retry %u/%u", tx_retries, MAX_TX_RETRIES);
            return ESP_FAIL;
        }
        ESP_LOGE(TAG, "Failed to send data after %u retries, event dropped", MAX_TX_RETRIES);
        tx_retries = 0;
        xQueueReceive(fpga_event_queue, &event, 0);
        return ESP_FAIL;
    }
    tx_retries = 0;
    xQueueReceive(fpga_event_queue, &event, 0);
    return ESP_OK;
}

esp_err_t halow_transport_send_payload(const uint8_t *data, size_t len){
    enum mmwlan_status status;
    uint8_t frame[PACKET_LENGTH] = {0};
    if (package_data(data, len, frame, PACKET_LENGTH) != ESP_OK) return ESP_FAIL;
    esp_pm_lock_acquire(tx_lock);
    status = mmwlan_tx(frame, PACKET_LENGTH);
    esp_pm_lock_release(tx_lock);
    return status == MMWLAN_SUCCESS ? ESP_OK : ESP_FAIL;
}

void wait_for_reconnection(void){
    esp_err_t err;
    uint32_t backoff_ms = RECONNECT_BACKOFF_MIN_MS;
    while(!halow_transport_is_link_up()){
        err = connect_halow_device();
        if(err == ESP_OK){
            ESP_LOGI(TAG, "Reconnected");
            break;
        }
        ESP_LOGW(TAG, "Can't connect the halow device: %d, retry in %lu ms", err, (unsigned long)backoff_ms);
        vTaskDelay(pdMS_TO_TICKS(backoff_ms));
        backoff_ms = backoff_ms * 2 > RECONNECT_BACKOFF_MAX_MS ? RECONNECT_BACKOFF_MAX_MS : backoff_ms * 2;
    }
}