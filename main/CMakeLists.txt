idf_component_register(SRCS "hello_world_main.c" 
                            "freertos/freertos_config.c" 
                            "hardware/hardware_config.c"
                            "tasks/magnetometer_read_task.c"
                            "tasks/sd_log_task.c"
                            "tasks/power_monitor_task.c"
                            "tasks/hmi_task.c"
                            "hardware/interrupts.c"
                            "wifi/wifi_init.c"
                            "wifi/webpage_measure.c"
                            "wifi/webpage_wifi_manager.c"
                            "wifi/webpage_graph.c"
                            "wifi/webpage_file_handler.c"
                            EMBED_FILES wifi/wifi_config.html wifi/graph.html


                            
                    INCLUDE_DIRS ""
                    REQUIRES qmc6310 i2c_slave_reader esp_driver_i2c esp_driver_gptimer esp_driver_gpio esp_timer hmi sdcard dataProcess ina260 esp_wifi nvs_flash esp_http_server https_client)
