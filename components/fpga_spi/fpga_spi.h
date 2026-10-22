#ifndef FPGA_SPI_H
#define FPGA_SPI_H

#include "driver/spi_master.h"
#include "driver/gpio.h"
#include <stdio.h>
#include "esp_log.h"

#define PIN_NUM_MISO 19
#define PIN_NUM_MOSI 23
#define PIN_NUM_CLK  18
#define PIN_NUM_CS   5

spi_bus_config_t buscfg = {
    .miso_io_num = PIN_NUM_MISO,
    .mosi_io_num = PIN_NUM_MOSI,
    .sclk_io_num = PIN_NUM_CLK,
    .quadwp_io_num = -1,
    .quadhd_io_num = -1,
    .max_transfer_sz = 4096,
};

spi_device_interface_config_t devcfg = {
    .clock_speed_hz = 1000000,     
    .mode = 0,                 
    .spics_io_num = PIN_NUM_CS,           
    .queue_size = 7,                
};

size_t buffer_size = 512; 
uint8_t *rx_buffer = heap_caps_malloc(buffer_size, MALLOC_CAP_DMA);

#endif // FPGA_SPI_H
