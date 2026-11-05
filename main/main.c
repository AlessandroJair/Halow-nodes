#include <stdio.h>
#include "mode_1.h"
#include "mode_2.h"
#define MODE_SELECTED 1
//MODE 0 = Full implementation: only send ID and timestamp and wait confirmation to send the other data
//MODE 1 = Full implementation
//MODE 2 = Test: SPI connection, Gateaway transmission
//MODE 3 = Benchmark implementation
void app_main(void){    
    gpio_sleep_sel_dis(CONFIG_MM_RESET_N);
    gpio_sleep_sel_dis(CONFIG_MM_WAKE);
    gpio_sleep_sel_dis(CONFIG_MM_BUSY);
    gpio_sleep_sel_dis(PIN_NUM_READY);
    gpio_sleep_sel_dis(PIN_NUM_REQ);
    gpio_sleep_sel_dis(CONFIG_MM_SPI_IRQ);
    gpio_sleep_sel_dis(CONFIG_MM_SPI_CS);
    #if MODE_SELECTED == 1
        mode_1_function();
    #elif MODE_SELECTED == 2
        mode_2_function();

#endif
}