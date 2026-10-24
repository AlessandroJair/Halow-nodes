idf_component_register(
    SRCS "mode1.c" "main.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES fpga_spi halow protocol
)