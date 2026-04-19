/*---------------------------------------------------------------------------
 * power_read_task  –  INA260 power monitor (1 Hz read, log every 10 s)
 *
 * Reads voltage / current / power at 1 Hz.
 * Accumulates charge.
 * Every 10 reads (10 s) pushes a misc_sample_t into miscQueue for SD
 * logging, and exposes the latest values for the web dashboard.
 *--------------------------------------------------------------------------*/
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "hmi.h"
#include "../hardware/hardware_config.h"
#include "../freertos/freertos_config.h"
#include "ina260.h"
#include "dataProcess.h"
#include <string.h>
#include <sys/time.h>

#define TAG          "pwr"
#define LOG_INTERVAL 10     /* log to misc CSV every N seconds */

/* Exposed for the web dashboard (read-only from other contexts) */
float g_ina_voltage     = 0.0f;
float g_ina_current     = 0.0f;
float g_ina_power       = 0.0f;
float g_charge_mAh      = 0.0f;

static ina260_t  ina_dev;
static float     accumulated_As = 0.0f;   /* ampere-seconds */

void power_read_task(void *pvParameters)
{
    ESP_LOGI(TAG, "task started");

    memset(&ina_dev, 0, sizeof(ina_dev));
    ESP_ERROR_CHECK(ina260_init_desc(&ina_dev, ina260_dev_handle));
    ESP_ERROR_CHECK(ina260_init(&ina_dev));
    ESP_ERROR_CHECK(ina260_set_config(&ina_dev,
                                      INA260_MODE_CONT_SHUNT_BUS,
                                      INA260_AVG_128,
                                      INA260_CT_2116, INA260_CT_2116));

    xEventGroupSetBits(initEventGroup, INA260_INIT_BIT);

    uint32_t tick_count = 0;

    while (1) {
        float v, i, p;
        ESP_ERROR_CHECK(ina260_get_bus_voltage(&ina_dev, &v));
        ESP_ERROR_CHECK(ina260_get_current(&ina_dev, &i));
        ESP_ERROR_CHECK(ina260_get_power(&ina_dev, &p));

        g_ina_voltage = v;
        g_ina_current = i;
        g_ina_power   = p;

        /* Accumulate charge (1 s interval assumed) */
        accumulated_As += i;                         /* A·s */
        g_charge_mAh   = (accumulated_As * 1000.0f) / 3600.0f;

        tick_count++;
        if (tick_count >= LOG_INTERVAL) {
            tick_count = 0;

            misc_sample_t ms;
            struct timeval tv;
            gettimeofday(&tv, NULL);
            ms.timestamp_ms = (int64_t)tv.tv_sec * 1000LL + tv.tv_usec / 1000;
            ms.ina_voltage  = v;
            ms.ina_current  = i;
            ms.ina_power    = p;
            ms.charge_mAh   = g_charge_mAh;

            xQueueSend(miscQueue, &ms, 0);
        }

        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
