#include "fpga_spi.h"

static const char *TAG = "FPGA_SPI";

spi_bus_config_t buscfg = {
    .miso_io_num = PIN_NUM_MISO,
    .mosi_io_num = PIN_NUM_MOSI,
    .sclk_io_num = PIN_NUM_CLK,
    .quadwp_io_num = -1,
    .quadhd_io_num = -1,
    .max_transfer_sz = 4096,
};

static spi_slave_transaction_t t[FPGA_SPI_QUEUED];
static spi_slave_transaction_t *done;
static uint16_t last_event_id = UINT16_MAX;
static uint16_t pending_event_id = UINT16_MAX;

static uint32_t events_dropped = 0;
static uint32_t events_enqueued = 0;
QueueHandle_t fpga_event_queue;

static void IRAM_ATTR ready_on(spi_slave_transaction_t *t){
    gpio_set_level(PIN_NUM_READY, 1);
}

static void IRAM_ATTR ready_off(spi_slave_transaction_t *t){
    gpio_set_level(PIN_NUM_READY, 0);
}

spi_slave_interface_config_t slvcfg = {
    .mode = 0,                 
    .spics_io_num = PIN_NUM_CS,           
    .queue_size = FPGA_SPI_QUEUED,
    .post_setup_cb = ready_on,
    .post_trans_cb = ready_off,
};

static uint16_t extract_id(const uint8_t *data){
    return ((uint16_t) data[0] << 5) | ((uint16_t) data[1] >> 3);
}

esp_err_t fpga_spi_init(void) {
    gpio_config_t io = { .pin_bit_mask = 1ULL << PIN_NUM_READY, .mode = GPIO_MODE_OUTPUT };
    esp_err_t err;

    err = gpio_config(&io);
    if(err != ESP_OK){
        return err;
    }

    err = spi_slave_initialize(FPGA_SPI_HOST, &buscfg, &slvcfg, SPI_DMA_CH_AUTO);
    if (err != ESP_OK) {
        spi_slave_free(FPGA_SPI_HOST);
        return err;
    }

    fpga_event_queue = xQueueCreate(FPGA_EVENT_QUEUE_LEN, sizeof(fpga_event_t));
    if(fpga_event_queue == NULL){
        ESP_LOGE(TAG, "Can't create event queue");
        return ESP_ERR_NO_MEM;
    }

    for (int i = 0; i < FPGA_SPI_QUEUED; i++) {
        uint8_t *rx_buffer = heap_caps_calloc(1, FPGA_SPI_TRANS_SIZE, MALLOC_CAP_DMA);
        if (rx_buffer == NULL){
            return ESP_ERR_NO_MEM;
        } 
        t[i] = (spi_slave_transaction_t){ 
            .length = FPGA_SPI_TRANS_SIZE * 8, 
            .rx_buffer = rx_buffer 
        };
        spi_slave_queue_trans(FPGA_SPI_HOST, &t[i], portMAX_DELAY);
    }

    ESP_LOGI(TAG, "FPGA SPI initialized successfully");

    return ESP_OK;
}

esp_err_t fpga_spi_read_raw(uint8_t *out){
    esp_err_t err = spi_slave_get_trans_result(FPGA_SPI_HOST,&done, portMAX_DELAY);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "SPI transmit failed");
        return err;
    }
    bool ok = done->trans_len >=FPGA_SPI_EVENT_SIZE*8;
    if(!ok){
        return ESP_ERR_INVALID_SIZE;
    }
    memcpy(out, done->rx_buffer, FPGA_SPI_EVENT_SIZE);
    spi_slave_queue_trans(FPGA_SPI_HOST, &t, portMAX_DELAY);
    return ESP_OK;
}

esp_err_t fpga_spi_read_event(void){
    fpga_event_t event;
    esp_err_t err = fpga_spi_read_raw(event.data);
    if (err != ESP_OK) {
        return err;
    }

    uint16_t current_event_id = extract_id(event.data);
    if (current_event_id == last_event_id) {
        return ESP_ERR_NOT_FOUND;
    }

    if (pending_event_id != UINT16_MAX && current_event_id != pending_event_id) {
        events_dropped++;
        ESP_LOGE(TAG,
                "Event %u missed. Total missed events: %lu",
                (unsigned)pending_event_id,
                (unsigned long)events_dropped);
        pending_event_id = UINT16_MAX;
    }

    if(xQueueSend(fpga_event_queue, &event, 0) != pdPASS){
        if (current_event_id != pending_event_id) {
            ESP_LOGW(TAG, "Full queue: event %u waiting", (unsigned)current_event_id);
            pending_event_id = current_event_id;
        }
        return ESP_ERR_NO_MEM;
    }

    pending_event_id = UINT16_MAX;
    last_event_id = current_event_id;
    events_enqueued++;

    ESP_LOGD(TAG, "Event %u in queue. Total: %lu",
            (unsigned)current_event_id,
            (unsigned long)events_enqueued);
    
    return ESP_OK;
}