idf_component_register(
    SRCS "test_fpga_spi.c" "test_halow_transport.c"
    INCLUDE_DIRS "."
    REQUIRES fpga_spi esp_timer
    PRIV_REQUIRES protocol
)
