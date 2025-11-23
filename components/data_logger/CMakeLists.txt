idf_component_register(
    SRCS "data_logger.c"
    INCLUDE_DIRS "."
    REQUIRES hm3301 bme688 scd41
)
