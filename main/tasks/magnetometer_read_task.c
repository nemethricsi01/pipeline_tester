/*---------------------------------------------------------------------------
 * sensor_read_task  –  200 Hz (timer-driven via task notification)
 *
 * Reads:
 *   1. QMC6310 magnetometer  (I2C1)
 *   2. I2C slave MCU          (I2C1, addr 0x20)
 *
 * Pushes ht_sample_t into:
 *   - htQueue     (for SD card logging, batch of 1000)
 *   - graphQueue  (for web graph, PSRAM ring, 6000 deep = 30 s)
 *--------------------------------------------------------------------------*/
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_err.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "qmc6310.h"
#include "i2c_slave_reader.h"
#include "hmi.h"
#include "dataProcess.h"
#include "../hardware/hardware_config.h"
#include "../freertos/freertos_config.h"
#include <string.h>
#include <sys/time.h>
#include <stdlib.h>

#define TAG "sensor"

/*---------------------------------------------------------------------------
 * Sync ESP32 system clock to GNSS UTC  (called from 200 Hz loop)
 *
 * Parses "HH:MM:SS" → settimeofday().  Only syncs every SYNC_INTERVAL_S
 * seconds to avoid jitter.  Between syncs the crystal keeps µs resolution.
 *--------------------------------------------------------------------------*/
#define GNSS_SYNC_INTERVAL_S  30

static void gnss_sync_system_time(const char *gnss_str)
{
    static int64_t last_sync_us = 0;
    static bool    ever_synced  = false;

    /* Validate format: must be at least "HH:MM:SS" */
    if (gnss_str[2] != ':' || gnss_str[5] != ':') return;

    int64_t now_mono = esp_timer_get_time();
    if (ever_synced && (now_mono - last_sync_us) < (GNSS_SYNC_INTERVAL_S * 1000000LL))
        return;   /* not time to resync yet */

    int h = (gnss_str[0] - '0') * 10 + (gnss_str[1] - '0');
    int m = (gnss_str[3] - '0') * 10 + (gnss_str[4] - '0');
    int s = (gnss_str[6] - '0') * 10 + (gnss_str[7] - '0');
    if (h > 23 || m > 59 || s > 59) return;          /* sanity */

    struct timeval tv = {
        .tv_sec  = h * 3600 + m * 60 + s,   /* seconds since midnight */
        .tv_usec = 0,
    };
    settimeofday(&tv, NULL);

    last_sync_us = now_mono;
    if (!ever_synced) {
        ESP_LOGI(TAG, "System clock synced to GNSS: %s", gnss_str);
        ever_synced = true;
    }
}

void sensor_read_task(void *pvParameters)
{
    ESP_LOGI(TAG, "task started");
    vTaskDelay(pdMS_TO_TICKS(500));

    /* --- Initialise QMC6310 magnetometer --- */
    esp_err_t ret = qmc6310_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "QMC6310 init failed");
        hmi_queue_state(HMI_ERROR);
        vTaskSuspend(NULL);          /* fatal – park the task */
    }
    xEventGroupSetBits(initEventGroup, MAGNETO_INIT_BIT);

    /* --- Start the 200-Hz hardware timer --- */
    magneto_timer_init();

    ESP_LOGI(TAG, "sensors ready, entering loop");

    while (1) {
        /* Block until the 200-Hz timer ISR gives us a notification */
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

        /* ---- Read magnetometer ---- */
        MagnetoData_t mag;
        ret = qmc6310_read(&mag);
        if (ret != ESP_OK) {
            continue;   /* skip this sample on transient I2C error */
        }

        /* ---- Read I2C slave (ADC voltage + GNSS time) ---- */
        i2c_slave_data_t slave = { .adc_voltage = 0.0f, .gnss_time = "" };
        esp_err_t slave_ret = i2c_slave_reader_read(&slave);
        if (slave_ret == ESP_OK && slave.gnss_time[0] != '\0') {
            gnss_sync_system_time(slave.gnss_time);
        }

        /* ---- Build the sample ---- */
        ht_sample_t sample;
        sample.timestamp_ms = mag.timestamp_ms;
        sample.mag_x        = mag.magnet_vals[0];
        sample.mag_y        = mag.magnet_vals[1];
        sample.mag_z        = mag.magnet_vals[2];
        sample.azimuth      = calculateAzimuth(mag.magnet_vals[1],
                                               mag.magnet_vals[0]);
        sample.adc_voltage  = slave.adc_voltage;

        /* ---- Enqueue for SD logging ---- */
        xQueueSend(htQueue, &sample, 0);

        /* ---- Enqueue for graph (ring-buffer style: drop oldest) ---- */
        if (uxQueueSpacesAvailable(graphQueue) == 0) {
            ht_sample_t discard;
            xQueueReceive(graphQueue, &discard, 0);
        }
        xQueueSend(graphQueue, &sample, 0);
    }
}
