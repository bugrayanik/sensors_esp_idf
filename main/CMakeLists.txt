idf_component_register(
    SRCS "main.c"
    INCLUDE_DIRS "."
    REQUIRES i2c_config hm3301 bme688 scd41 wifi_manager mqtt_manager time_sync power_monitor data_logger
)
