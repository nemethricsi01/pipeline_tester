/*---------------------------------------------------------------------------
 * webpage_graph.c  –  HTTP handlers for /graph, /data, /power_data
 *--------------------------------------------------------------------------*/
#include "webpages.h"
#include "dataProcess.h"
#include "esp_log.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <sys/time.h>

extern QueueHandle_t graphQueue;

/* INA260 live values (set in power_read_task) */
extern float g_ina_voltage, g_ina_current, g_ina_power, g_charge_mAh;



#define TAG "graph"

/*---------------------------------------------------------------------------
 * GET /graph  – serve the HTML page (embedded binary)
 *--------------------------------------------------------------------------*/
esp_err_t graph_index_handler(httpd_req_t *req)
{
    extern const unsigned char graph_html_start[] asm("_binary_graph_html_start");
    extern const unsigned char graph_html_end[]   asm("_binary_graph_html_end");
    const size_t len = graph_html_end - graph_html_start;

    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, (const char *)graph_html_start, len);
    return ESP_OK;
}

/*---------------------------------------------------------------------------
 * GET /data  – JSON array of high-throughput samples from graphQueue
 *
 * JSON per sample:
 *   {"t":123456,"mx":1.2,"my":3.4,"mz":5.6,"az":72.5,"adc":0.45,"gt":"12:34:56"}
 *
 * Buffer is in external RAM (500 KB).
 *--------------------------------------------------------------------------*/
#include "esp_heap_caps.h"
static char *json_buf = NULL;
#define JSON_BUF_SIZE (256 * 1024)

esp_err_t graph_data_handler(httpd_req_t *req)
{
    /* Lazy-allocate JSON buffer in PSRAM */
    if (!json_buf) {
        json_buf = heap_caps_malloc(JSON_BUF_SIZE, MALLOC_CAP_SPIRAM);
        if (!json_buf) {
            httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "OOM");
            return ESP_FAIL;
        }
    }

    UBaseType_t n = uxQueueMessagesWaiting(graphQueue);
    size_t off = 0;

    off += snprintf(json_buf + off, JSON_BUF_SIZE - off, "[");

    for (UBaseType_t i = 0; i < n; i++) {
        ht_sample_t s;
        if (xQueueReceive(graphQueue, &s, 0) != pdPASS) break;

        if (i > 0) json_buf[off++] = ',';

        off += snprintf(json_buf + off, JSON_BUF_SIZE - off,
                        "{\"t\":%lld,\"mx\":%.2f,\"my\":%.2f,\"mz\":%.2f,"
                        "\"az\":%.1f,\"adc\":%.3f}",
                        s.timestamp_ms,
                        s.mag_x, s.mag_y, s.mag_z,
                        s.azimuth, s.adc_voltage);

        /* Yield every 200 items to avoid HTTPD watchdog */
        if (i % 200 == 199) {
            vTaskDelay(1);
        }
        if (off >= JSON_BUF_SIZE - 128) {
            ESP_LOGW(TAG, "JSON buffer nearly full, truncating");
            break;
        }
    }

    off += snprintf(json_buf + off, JSON_BUF_SIZE - off, "]");

    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, json_buf, off);
    return ESP_OK;
}

/*---------------------------------------------------------------------------
 * GET /power_data  – single JSON object with latest INA260 readings
 *--------------------------------------------------------------------------*/
esp_err_t power_data_handler(httpd_req_t *req)
{
    char buf[160];
    /* Generate time string from system clock (synced to GNSS) */
    char tbuf[TIME_STR_LEN];
    struct timeval tv;
    gettimeofday(&tv, NULL);
    int64_t ms_now = (int64_t)tv.tv_sec * 1000LL + tv.tv_usec / 1000;
    timestamp_ms_to_timestr(ms_now, tbuf, sizeof(tbuf));

    int len = snprintf(buf, sizeof(buf),
                       "{\"gt\":\"%s\",\"v\":%.3f,\"i\":%.4f,\"p\":%.4f,\"q\":%.2f}",
                       tbuf,
                       g_ina_voltage, g_ina_current, g_ina_power, g_charge_mAh);

    httpd_resp_set_type(req, "application/json");
    httpd_resp_send(req, buf, len);
    return ESP_OK;
}
