idf_component_register(
    SRCS "hm3301.c"
    INCLUDE_DIRS "."
    REQUIRES i2c_config
)

# Note: Following Seeed Studio official HM3301 library implementation
# https://github.com/Seeed-Studio/Seeed_PM2_5_sensor_HM3301
