#ifndef TEST_HALOW_TRANSPORT
#define TEST_HALOW_TRANSPORT

#include "halow_transport.h"
#include "protocol.h"
#include "driver/gpio.h"
#include "esp_timer.h"

#define BURST_PERIOD_MS 50
#define BURST_N 100
#define BUTTON_GPIO GPIO_NUM_0
void halow_test_function(void);
#endif
