#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "mode1.h"
//MODE 1 = Full implementation
//MODE 2 = Test Node-Node
//MODE 3 = Benchmark implementation
#define MODE_SELECTED 1

void app_main(void)
{
#if MODE_SELECTED == 1
    mode_1_function();
#endif
}