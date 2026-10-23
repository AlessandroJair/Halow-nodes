#ifndef FPGA_SPI_H
#define FPGA_SPI_H

#include <string.h>
#include <stdio.h>
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "protocol.h"


#define PIN_NUM_MISO 19
#define PIN_NUM_MOSI 23
#define PIN_NUM_CLK  18
#define PIN_NUM_CS   5

#define FPGA_CLOCK_SPEED_HZ 1000000 
#define BUFFER_SIZE 512
#define FPGA_SPI_EVENT_SIZE 19


static uint16_t extract_id(const uint8_t *data);
esp_err_t fpga_spi_init();
esp_err_t fpga_spi_read_event(uint8_t *data);

#endif // FPGA_SPI_H
