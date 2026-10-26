#include "mode1.h"
uint8_t data_pack[FPGA_SPI_EVENT_SIZE];
esp_err_t err;
static const char *TAG = "MODEL_1";

static void wait_for_reconnection(){
    while(!halow_transport_is_link_up()){
        ESP_LOGI(TAG, "Enlace caído. Próxima comprobación");
        if(halow_transport_is_link_up()){
            ESP_LOGI(TAG, "Reconnected");
            break;
        }
        connect_halow_device();
    }
}

void mode_1_function(){
    fpga_spi_init();
    halow_transport_init();
    connect_halow_device();
    while(1){
        if(!halow_transport_is_link_up()){
            wait_for_reconnection();
            continue;
        }
        err = fpga_spi_read_event(&data_pack);
        if (event_id_changed == true && halow_transport_is_link_up()){
            halow_transport_send(&data_pack, sizeof(data_pack));
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}