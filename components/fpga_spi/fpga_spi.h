#ifndef FPGA_SPI_H
#define FPGA_SPI_H

#include <string.h>
#include "driver/spi_slave.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "protocol.h"

#define FPGA_SPI_HOST   SPI3_HOST
#define PIN_NUM_MISO 13
#define PIN_NUM_MOSI 11
#define PIN_NUM_CLK  12
#define PIN_NUM_CS   10

#define PIN_NUM_READY   14
#define PIN_NUM_REQ     15

#define FPGA_SPI_TRANS_SIZE 20 //Real: 19 bytes, but DMA requires a length of multiples of 4 bytes
#define FPGA_SPI_EVENT_SIZE 19
#define FPGA_EVENT_QUEUE_LEN  64
#define FPGA_SPI_QUEUED 4

typedef struct{
    uint8_t data[FPGA_SPI_EVENT_SIZE];
} fpga_event_t;
extern QueueHandle_t fpga_event_queue;

esp_err_t fpga_spi_init(void);
esp_err_t fpga_spi_bus_start(void);
esp_err_t fpga_spi_bus_stop(void);
esp_err_t fpga_spi_read_raw(uint8_t *out);
esp_err_t fpga_spi_read_event(void);

#endif // FPGA_SPI_H
