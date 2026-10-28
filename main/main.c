#include <stdio.h>
#include "mode_1.h"
#define MODE_SELECTED 1
//MODE 1 = Full implementation
//MODE 2 = Test: SPI connection, Gateaway transmission
//MODE 3 = Benchmark implementation
void app_main(void){
#if MODE_SELECTED == 1
    mode_1_function();
#else if MODE_SELECTED == 2

#endif
}