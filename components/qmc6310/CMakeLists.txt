idf_component_register(
    SRCS "qmc6310.c"
    INCLUDE_DIRS "."
    REQUIRES esp_driver_i2c esp_timer
)