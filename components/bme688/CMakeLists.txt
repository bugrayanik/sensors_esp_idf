idf_component_register(
    SRCS "bme688.c" "bme68x.c"
    INCLUDE_DIRS "."
    REQUIRES i2c_config
)

# Note: BME68X_USE_FPU is already defined in bme68x_defs.h by default
