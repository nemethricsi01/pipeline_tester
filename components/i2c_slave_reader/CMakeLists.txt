idf_component_register(SRCS "i2c_slave_reader.c"
                       INCLUDE_DIRS "."
                       REQUIRES esp_driver_i2c log)
