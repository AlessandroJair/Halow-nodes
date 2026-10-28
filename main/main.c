#include <stdio.h>
#include "fpga_spi.h"
#include "halow_transport.h"

static const char *TAG = "MAIN";

static void wait_for_reconnection(){
    esp_err_t err;
    while(!halow_transport_is_link_up()){
        ESP_LOGI(TAG, "Enlace caído. Próxima comprobación");
        if(halow_transport_is_link_up()){
            ESP_LOGI(TAG, "Reconnected");
            break;
        }
        err = connect_halow_device();
        if(err!=ESP_OK){
            ESP_LOGI(TAG, "Can't connect the halow device: %d", err);
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

static void fpga_reader_task(void *arg){
    while(1){
        fpga_spi_read_event();
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void app_main(void){
    ESP_ERROR_CHECK(fpga_spi_init());
    xTaskCreate(fpga_reader_task, "fpga_reader", 4096, NULL, 5, NULL);
    ESP_ERROR_CHECK(halow_transport_init());
    while(halow_transport_scan() != ESP_OK){
        ESP_LOGW(TAG, "Gateway no encontrado, reintentando scan");
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
    ESP_LOGI(TAG, "Iniciando modo 1");
    while(1){
        if(!halow_transport_is_link_up() && scan_completed && gateway_found){
            wait_for_reconnection();
            continue;
        }
        if(halow_transport_is_link_up()){
            halow_transport_send();
        }
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}