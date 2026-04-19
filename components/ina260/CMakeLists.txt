idf_component_register(
    SRCS "ina260.c"
    INCLUDE_DIRS "."
    REQUIRES esp_driver_i2c log
)
