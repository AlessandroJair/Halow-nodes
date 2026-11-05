idf_component_register(
    SRCS "link.c" "scan.c" "halow_transport.c"
    INCLUDE_DIRS "."
    REQUIRES driver protocol fpga_spi morselib mm_shims esp_pm
)