idf_component_register(
    SRCS "mode_1.c" "main.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES fpga_spi halow protocol
)