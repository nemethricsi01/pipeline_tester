/*---------------------------------------------------------------------------
 * Pipeline Tester – main entry point
 *
 * Hardware:
 *   - QMC6310 magnetometer         (I2C1, GPIO 17/18)
 *   - I2C slave MCU  @ 0x20        (I2C1, GPIO 17/18)
 *   - INA260 power monitor          (I2C0, GPIO 15/16, via i2cdev)
 *   - SD card (SPI)
 *   - WS2812 status LED (GPIO 48)
 *
 * Tasks:
 *   Core 0: sensor_read_task (200 Hz), power_read_task (1 Hz), gpio_read_task
 *   Core 1: sd_log_task, hmi_task
 *--------------------------------------------------------------------------*/
#include <stdio.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"

#include "freertos/freertos_config.h"
#include "hardware/hardware_config.h"
#include "wifi/wifi_init.h"
#include "hmi.h"

#include "esp_event.h"
#include "nvs_flash.h"

#define TAG "main"

void app_main(void)
{
    /* --- Hardware init --- */
    i2c_magneto_init();
    i2c_ina_init();         /* sets up I2C0 (new driver) for INA260 + RPi slave */
    ESP_LOGI(TAG, "hardware initialised");

    /* --- FreeRTOS objects --- */
    init_freertos();
    ESP_LOGI(TAG, "freertos initialised");

    /* --- Create tasks --- */
    create_tasks();
    ESP_LOGI(TAG, "tasks created");

    /* --- Wait for sensor init feedback --- */
    hmi_queue_state(HMI_INIT);
    hmi_wait_for_init();
    ESP_LOGI(TAG, "all peripherals OK");

    /* --- WiFi / web server --- */
    nvs_init();
    wifi_init_sta();

    /* Main loop – nothing to do, all work is in FreeRTOS tasks */
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
