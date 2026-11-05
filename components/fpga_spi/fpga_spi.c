#include "fpga_spi.h"

static const char *TAG = "FPGA_SPI";

static const spi_bus_config_t buscfg = {
    .miso_io_num = PIN_NUM_MISO,
    .mosi_io_num = PIN_NUM_MOSI,
    .sclk_io_num = PIN_NUM_CLK,
    .quadwp_io_num = -1,
    .quadhd_io_num = -1,
    .max_transfer_sz = 4096,
};

static spi_slave_transaction_t t[FPGA_SPI_QUEUED];
static uint16_t last_event_id = UINT16_MAX;
static uint32_t events_enqueued = 0;
static uint32_t events_dropped = 0;
QueueHandle_t fpga_event_queue;

static void IRAM_ATTR ready_on(spi_slave_transaction_t *t){
    gpio_set_level(PIN_NUM_READY, 1);
}

static void IRAM_ATTR ready_off(spi_slave_transaction_t *t){
    gpio_set_level(PIN_NUM_READY, 0);
}

static const spi_slave_interface_config_t slvcfg = {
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
    esp_err_t err;
    gpio_config_t io;

    io = (gpio_config_t){ .pin_bit_mask = 1ULL << PIN_NUM_READY, .mode = GPIO_MODE_OUTPUT };
    err = gpio_config(&io);
    if(err != ESP_OK){
        return err;
    }

    io = (gpio_config_t){ .pin_bit_mask = 1ULL << PIN_NUM_REQ, .mode = GPIO_MODE_INPUT };
    err = gpio_config(&io);
    if(err != ESP_OK){
        return err;
    }

    gpio_set_pull_mode(PIN_NUM_MOSI, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(PIN_NUM_CLK, GPIO_PULLUP_ONLY);
    gpio_set_pull_mode(PIN_NUM_CS, GPIO_PULLUP_ONLY);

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
    }

    ESP_LOGI(TAG, "FPGA SPI initialized successfully");

    return ESP_OK;
}

esp_err_t fpga_spi_bus_start(void){
    esp_err_t err;
    err = spi_slave_initialize(FPGA_SPI_HOST, &buscfg, &slvcfg, SPI_DMA_CH_AUTO);
    if (err != ESP_OK) {
        spi_slave_free(FPGA_SPI_HOST);
        return err;
    }
    for (int i = 0; i < FPGA_SPI_QUEUED; i++)
        spi_slave_queue_trans(FPGA_SPI_HOST, &t[i], portMAX_DELAY);
    return ESP_OK;
}

esp_err_t fpga_spi_bus_stop(void){
    esp_err_t err;
    // Drain pending transactions. These codes mean a transaction was consumed;
    // anything else (timeout or driver error) means nothing left to read.
    do {
        err = fpga_spi_read_event();
    } while (err == ESP_OK || err == ESP_ERR_NOT_FOUND ||
             err == ESP_ERR_NO_MEM || err == ESP_ERR_INVALID_SIZE);

    err = spi_slave_free(FPGA_SPI_HOST);
    if (err != ESP_OK) {
        return err;
    }
    gpio_set_level(PIN_NUM_READY, 0);
    return ESP_OK;
}

esp_err_t fpga_spi_read_raw(uint8_t *out){
    spi_slave_transaction_t *done;
    esp_err_t err = spi_slave_get_trans_result(FPGA_SPI_HOST, &done, pdMS_TO_TICKS(20));
    if (err != ESP_OK) {
        if (err != ESP_ERR_TIMEOUT) {
            ESP_LOGE(TAG, "Failed to get SPI transaction: %s", esp_err_to_name(err));
        }
        return err;
    }

    size_t received_bits = done->trans_len;
    bool ok = received_bits >=FPGA_SPI_EVENT_SIZE*8;
    if (ok) {
        memcpy(out, done->rx_buffer, FPGA_SPI_EVENT_SIZE);
    }


    err = spi_slave_queue_trans(FPGA_SPI_HOST, done, portMAX_DELAY);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to requeue SPI transaction");
        return err;
    }

    if (!ok) {
        ESP_LOGE(TAG, "Invalid SPI transfer size: received %u bits, expected at least %u bits",
                (unsigned int)received_bits,
                (unsigned int)(FPGA_SPI_EVENT_SIZE * 8));

        return ESP_ERR_INVALID_SIZE;
    }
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

    if(xQueueSend(fpga_event_queue, &event, 0) != pdPASS) {
        events_dropped++;
        ESP_LOGW(TAG, "Queue full, event %u dropped. Total dropped: %lu",
                (unsigned)current_event_id, (unsigned long)events_dropped);
        return ESP_ERR_NO_MEM;
    }
    
    last_event_id = current_event_id;
    events_enqueued++;

    ESP_LOGD(TAG, "Event %u in queue. Total: %lu",
            (unsigned)current_event_id,
            (unsigned long)events_enqueued);
    
    return ESP_OK;
}