#include "fpga_spi.h"

static const char *TAG = "FPGA_SPI";
bool event_id_changed = true;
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
static uint16_t last_event_id = 0;

static uint16_t extract_id(const uint8_t *data){
    return ((uint16_t) data[0] << 5) | ((uint16_t) data[1] >> 3);
}

esp_err_t fpga_spi_init() {
    esp_err_t ret;
    ret = spi_bus_initialize(SPI2_HOST, &buscfg, 1);
    if (ret != ESP_OK) {
        return ret;
    }
    ret = spi_bus_add_device(SPI2_HOST, &devcfg, &spi_device);
    if (ret != ESP_OK) {
        spi_bus_free(SPI2_HOST);
        return ret;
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
        
        spi_bus_free(SPI2_HOST);
        return ESP_FAIL;
    }

    memset(tx_buffer, 0, BUFFER_SIZE);
    memset(rx_buffer, 0, BUFFER_SIZE);

    ESP_LOGI(TAG, "FPGA SPI initialized successfully");
    return ESP_OK;
}

esp_err_t fpga_spi_read_event(uint8_t *data){
    esp_err_t ret;
    memset(&t, 0, sizeof(t));
    t.length = FPGA_SPI_EVENT_SIZE * 8;
    t.rx_buffer = rx_buffer;
    t.tx_buffer = tx_buffer;

    ret = spi_device_transmit(spi_device, &t);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SPI transmit failed");
        return ret;
    }

    uint16_t current_event_id = extract_id(rx_buffer); 

    if (current_event_id == last_event_id) {
        event_id_changed = false;
        return ESP_OK;
    }

    event_id_changed = true;

    last_event_id = current_event_id;

    memcpy(data, rx_buffer, FPGA_SPI_EVENT_SIZE);
    return ESP_OK;
}