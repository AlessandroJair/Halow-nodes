#include "test_fpga_spi.h"

static const char *TAG = "TEST_FPGA_SPI";

#define TEST_READ_PERIOD_MS   100
#define TEST_SUMMARY_PERIOD_US 1000000
#define TEST_MAX_MISMATCH_LOGS 10

// Fixed pattern
const uint8_t test_event[FPGA_SPI_EVENT_SIZE] = {
    0x01, 0x23, 0x45, 0x67, 0x89,
    0xAB, 0xCD, 0xEF, 0x10, 0x32,
    0x54, 0x76, 0x98, 0xBA, 0xDC,
    0xFE, 0xAA, 0x55, 0xA5
};

static uint32_t count_bit_errors(const uint8_t *expected, const uint8_t *received, size_t length){
    uint32_t errors = 0;
    for(size_t i = 0; i < length; i++){
        errors += __builtin_popcount(expected[i] ^ received[i]);
    }
    return errors;
}

static void log_mismatch(const uint8_t *expected, const uint8_t *received, size_t length){
    for(size_t i = 0; i < length; i++){
        if(expected[i] != received[i]){
            ESP_LOGE(TAG, "Mismatch at byte %u: expected 0x%02X, received 0x%02X",
                     (unsigned)i, expected[i], received[i]);
        }
    }
}

void spi_test_function(void){
    ESP_ERROR_CHECK(fpga_spi_init());
    ESP_ERROR_CHECK(fpga_spi_bus_start());

    uint8_t rx[FPGA_SPI_EVENT_SIZE];
    uint32_t reads = 0;
    uint32_t bad = 0;
    uint32_t spi_fail = 0;
    uint64_t bit_errors = 0;
    int64_t last_summary = esp_timer_get_time();

    ESP_LOGI(TAG, "SPI test started: one read every %d ms", TEST_READ_PERIOD_MS);

    while(1){
        if(fpga_spi_read_raw(rx) != ESP_OK){
            spi_fail++;
        }else{
            reads++;
            uint32_t errors = count_bit_errors(test_event, rx, sizeof(rx));
            if(errors){
                bad++;
                bit_errors += errors;
                if(bad <= TEST_MAX_MISMATCH_LOGS){
                    log_mismatch(test_event, rx, sizeof(rx));
                }
            }
        }

        if(esp_timer_get_time() - last_summary >= TEST_SUMMARY_PERIOD_US){
            double ber = reads ? (double)bit_errors / ((double)reads * sizeof(rx) * 8) : 0.0;
            ESP_LOGI(TAG, "reads=%lu ok=%lu bad=%lu spi_fail=%lu bit_errors=%llu BER=%.2e",
                    (unsigned long)reads, (unsigned long)(reads - bad), (unsigned long)bad,
                    (unsigned long)spi_fail, (unsigned long long)bit_errors, ber);
            last_summary = esp_timer_get_time();
        }

        vTaskDelay(pdMS_TO_TICKS(TEST_READ_PERIOD_MS));
    }
}
