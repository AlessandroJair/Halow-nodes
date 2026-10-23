idf_component_register(
    SRCS "scan.c" "halow_transport.c"
    INCLUDE_DIRS "."
    PRIV_REQUIRES driver protocol morselib mm_shims
)