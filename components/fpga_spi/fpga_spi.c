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

spi_device_interface_config_t devcfg = {
    .clock_speed_hz = FPGA_CLOCK_SPEED_HZ,
    .mode = 0,                 
    .spics_io_num = PIN_NUM_CS,           
    .queue_size = 7,                
};

static spi_device_handle_t spi_device;
static spi_transaction_t t;
static uint8_t *tx_buffer = NULL;
static uint8_t *rx_buffer = NULL;
static uint16_t last_event_id = UINT16_MAX;
static uint16_t pending_event_id = UINT16_MAX; // event that didn't fit in the queue yet

static uint32_t events_dropped = 0;
static uint32_t events_enqueued = 0;
QueueHandle_t fpga_event_queue;

static uint16_t extract_id(const uint8_t *data){
    return ((uint16_t) data[0] << 5) | ((uint16_t) data[1] >> 3);
}

esp_err_t fpga_event_queue_init(void){
    fpga_event_queue = xQueueCreate(FPGA_EVENT_QUEUE_LEN, sizeof(fpga_event_t));
    if(fpga_event_queue == NULL){
        ESP_LOGE(TAG, "Can't create event queue");
        return ESP_ERR_NO_MEM;
    }
    return ESP_OK;
}

esp_err_t fpga_spi_init(void) {
    esp_err_t err;
    err = spi_bus_initialize(FPGA_SPI_HOST, &buscfg, SPI_DMA_CH_AUTO);
    if (err != ESP_OK) {
        return err;
    }
    err = spi_bus_add_device(FPGA_SPI_HOST, &devcfg, &spi_device);
    if (err != ESP_OK) {
        spi_bus_free(FPGA_SPI_HOST);
        return err;
    }

    rx_buffer = heap_caps_malloc(BUFFER_SIZE, MALLOC_CAP_DMA);
    tx_buffer = heap_caps_malloc(BUFFER_SIZE, MALLOC_CAP_DMA);

    if(rx_buffer == NULL || tx_buffer == NULL) {
        ESP_LOGE(TAG, "Failed to allocate memory for RX buffer");
        heap_caps_free(rx_buffer);
        heap_caps_free(tx_buffer);

        rx_buffer = NULL;
        tx_buffer = NULL;

        spi_bus_remove_device(spi_device);
        spi_device = NULL;
        
        spi_bus_free(FPGA_SPI_HOST);
        return ESP_FAIL;
    }

    memset(tx_buffer, 0, BUFFER_SIZE);
    memset(rx_buffer, 0, BUFFER_SIZE);

    ESP_LOGI(TAG, "FPGA SPI initialized successfully");

    err = fpga_event_queue_init();
    if(err != ESP_OK){
        ESP_LOGE(TAG, "Failed to initialize FPGA event queue: %s",
             esp_err_to_name(err));
        return err;
    }
    return ESP_OK;
}

esp_err_t fpga_spi_read_event(void){
    esp_err_t err;
    memset(&t, 0, sizeof(t));
    t.length = FPGA_SPI_EVENT_SIZE * 8;
    t.rx_buffer = rx_buffer;
    t.tx_buffer = tx_buffer;

    err = spi_device_transmit(spi_device, &t);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "SPI transmit failed");
        return err;
    }

    uint16_t current_event_id = extract_id(rx_buffer); 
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

    fpga_event_t event;
    memcpy(event.data, rx_buffer, FPGA_SPI_EVENT_SIZE);

    if(xQueueSend(fpga_event_queue, &event, 0) != pdPASS){
        if (current_event_id != pending_event_id) {
            ESP_LOGW(TAG, "Cola llena: evento %u en espera", (unsigned)current_event_id);
            pending_event_id = current_event_id;
        }
        return ESP_ERR_NO_MEM;
    }

    pending_event_id = UINT16_MAX;
    last_event_id = current_event_id;
    events_enqueued++;

    ESP_LOGD(TAG, "Evento %u encolado. Total: %lu",
             (unsigned)current_event_id,
             (unsigned long)events_enqueued);
    
    return ESP_OK;
}