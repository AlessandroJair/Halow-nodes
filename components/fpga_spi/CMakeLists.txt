idf_component_register(
    SRCS "fpga_spi.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES driver protocol
)