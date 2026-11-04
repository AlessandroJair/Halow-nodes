#include "mode_1.h"

static const char *TAG = "MODE 1";
static SemaphoreHandle_t req_sem;

static void IRAM_ATTR req_isr(void *arg){
    gpio_intr_disable(PIN_NUM_REQ);
    BaseType_t hp = pdFALSE;
    xSemaphoreGiveFromISR(req_sem, &hp);
    if (hp){
        portYIELD_FROM_ISR();
    } 
}

static void fpga_reader_task(void *arg){
    while(1){
        xSemaphoreTake(req_sem, portMAX_DELAY);
        if (fpga_spi_bus_start() == ESP_OK) {
            while (gpio_get_level(PIN_NUM_REQ)) {
                fpga_spi_read_event();
            }
            fpga_spi_bus_stop();
        }
        gpio_intr_enable(PIN_NUM_REQ);
    }
}

esp_pm_config_t pm = {
    .max_freq_mhz = 80,
    .min_freq_mhz = 40,
    .light_sleep_enable = true,
};

void mode_1_function(void){
    esp_err_t err;
    ESP_ERROR_CHECK(esp_pm_configure(&pm));
    ESP_ERROR_CHECK(halow_transport_init());
    ESP_ERROR_CHECK(fpga_spi_init());

    req_sem = xSemaphoreCreateBinary();
    err = gpio_install_isr_service(0);
    if(err != ESP_OK){
        ESP_LOGE(TAG, "Failed to install GPIO ISR service");
        ESP_ERROR_CHECK(err);
    }
    gpio_isr_handler_add(PIN_NUM_REQ, req_isr, NULL);

    gpio_wakeup_enable(PIN_NUM_REQ, GPIO_INTR_HIGH_LEVEL);
    esp_sleep_enable_gpio_wakeup();
    gpio_intr_enable(PIN_NUM_REQ);
    
    xTaskCreate(fpga_reader_task, "fpga_reader", 4096, NULL, 5, NULL);
    while(halow_transport_scan() != ESP_OK){
        ESP_LOGW(TAG, "Gateway not found, retrying scan");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    ESP_LOGI(TAG, "Begin communication");
    while(1){
        if(!halow_transport_is_link_up() && scan_completed && gateway_found){
            wait_for_reconnection();
            continue;
        }
        if(halow_transport_is_link_up()){
            if(halow_transport_send() != ESP_OK){
                vTaskDelay(pdMS_TO_TICKS(100));
            }
        } else {
            vTaskDelay(pdMS_TO_TICKS(100));
        }
    }
}