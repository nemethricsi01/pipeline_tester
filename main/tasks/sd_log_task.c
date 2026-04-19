/*---------------------------------------------------------------------------
 * sd_log_task  –  dual-file CSV writer  (Core 1, priority 6)
 *
 * File 1:  /sdcard/ht_data.csv   – high-throughput (200 Hz, batch of 1000)
 *          time,mag_x,mag_y,mag_z,azimuth,adc_voltage
 *
 * File 2:  /sdcard/miscdata.csv  – slow data (every 10 s)
 *          time,voltage_V,current_A,power_W,charge_mAh
 *--------------------------------------------------------------------------*/
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "hmi.h"
#include "sd.h"
#include "../freertos/freertos_config.h"
#include "dataProcess.h"

#define TAG "sd_log"

void sd_log_task(void *pvParameters)
{
    vTaskDelay(pdMS_TO_TICKS(1000));
    ESP_LOGI(TAG, "task started");

    sd_init();   /* mount SD, create/open both CSV files with headers */

    while (1) {
        /* ---- High-throughput file ---- */
        if (uxQueueMessagesWaiting(htQueue) >= HT_BATCH_SIZE) {
            int64_t t0 = esp_timer_get_time();

            FILE *ht_file = fopen("/sdcard/ht_data.csv", "a");
            if (ht_file) {
                ht_sample_t s;
                char tbuf[TIME_STR_LEN];
                while (xQueueReceive(htQueue, &s, 0) == pdPASS) {
                    timestamp_ms_to_timestr(s.timestamp_ms, tbuf, sizeof(tbuf));
                    fprintf(ht_file,
                            "%s,%.4f,%.4f,%.4f,%.2f,%.4f\n",
                            tbuf,
                            s.mag_x, s.mag_y, s.mag_z,
                            s.azimuth,
                            s.adc_voltage);
                }
                fclose(ht_file);

                int64_t dt = (esp_timer_get_time() - t0) / 1000;
                ESP_LOGI(TAG, "HT flush %d ms", (int)dt);
            } else {
                ESP_LOGE(TAG, "failed to open ht_data.csv");
                hmi_queue_state(HMI_ERROR);
            }
        }

        /* ---- Misc file ---- */
        {
            misc_sample_t ms;
            while (xQueueReceive(miscQueue, &ms, 0) == pdPASS) {
                FILE *misc_file = fopen("/sdcard/miscdata.csv", "a");
                if (misc_file) {
                    char tbuf[TIME_STR_LEN];
                    timestamp_ms_to_timestr(ms.timestamp_ms, tbuf, sizeof(tbuf));
                    fprintf(misc_file,
                            "%s,%.3f,%.4f,%.4f,%.4f\n",
                            tbuf,
                            ms.ina_voltage,
                            ms.ina_current,
                            ms.ina_power,
                            ms.charge_mAh);
                    fclose(misc_file);
                } else {
                    ESP_LOGE(TAG, "failed to open miscdata.csv");
                    hmi_queue_state(HMI_ERROR);
                }
            }
        }

        vTaskDelay(pdMS_TO_TICKS(5));
    }
}
