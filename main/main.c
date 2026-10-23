#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "mode1.h"

#define MODE_SELECTED 1
d
void app_main(void)
{
#if MODE_SELECTED == 1
    mode_1_function();
}