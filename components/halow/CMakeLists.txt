idf_component_register(
    SRCS "link.c" "scan.c" "halow_transport.c"
    INCLUDE_DIRS "."
    REQUIRES driver protocol morselib mm_shims
)