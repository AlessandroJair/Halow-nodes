#include <stdio.h>
#include "mode_1.h"
#include "mode_2.h"
#define MODE_SELECTED 1
//MODE 0 = Full implementation: only send ID and timestamp and wait confirmation to send the other data
//MODE 1 = Full implementation
//MODE 2 = Test: SPI connection, Gateaway transmission
//MODE 3 = Benchmark implementation
void app_main(void){
#if MODE_SELECTED == 1
    mode_1_function();
#elif MODE_SELECTED == 2
    mode_2_function();

#endif
}