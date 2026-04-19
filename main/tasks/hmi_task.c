#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_err.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "hmi.h"
#include "../freertos/freertos_config.h"
#include "http.h"

void hmi_task(void *pvParameters)
{
    ESP_LOGI("hmi_task", "task started");
    hmi_led_init();
    HMIState hmiState = HMI_INIT;
    while(1)
    {
        xQueueReceive(hmiQueue, &hmiState, portMAX_DELAY);
        hmi_setstate(hmiState);
        vTaskDelay(pdMS_TO_TICKS(100));
    }
}

void gpio_read_task(void *pvParameters)
{
    ESP_LOGI("gpio_read_task", "task started");
    gpio_set_direction(0, GPIO_MODE_INPUT);
    while(1)
    {
        int level = gpio_get_level(GPIO_NUM_0);
        if(level == 0)
        {
            extern TimerHandle_t Timer30s;
            if(xTimerIsTimerActive(Timer30s) == pdFALSE)
            {
                xTimerStart(Timer30s, 0);
            }
        }
        vTaskDelay(pdMS_TO_TICKS(50));
    }
}


void http_login_task(void *pvParameters) {
    http_login();
    vTaskDelete(NULL);
}

void Timer30sCallback(TimerHandle_t xTimer) {
    ESP_LOGI("Timer", "Timer expired");
    xTaskCreate(http_login_task, "http_login", 4096, NULL, 10, NULL);
}