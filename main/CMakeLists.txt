idf_component_register(
    SRCS "main.c" "mode_1.c" "mode_2.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES fpga_spi halow protocol tests esp_pm
)