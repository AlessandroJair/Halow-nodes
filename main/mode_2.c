#include "mode_2.h"
#define TEST_MODE 1
// 1: SPI TEST
// 2: HALOW_TEST
void mode_2_function(void){
#if TEST_MODE == 1
    spi_test_function();
#elif TEST_MODE == 2
    halow_test_function();
#endif
}
