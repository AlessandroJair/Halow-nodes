#include "model_0.h"

void mode_0_function(void){
    ESP_ERROR_CHECK(halow_transport_init());
    ESP_ERROR_CHECK(fpga_spi_init());

}