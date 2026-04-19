#include "freertos_config.h"
#include "hmi.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include <string.h>

/*---------------------------------------------------------------------------
 * Queue / event-group / task handles  (global)
 *--------------------------------------------------------------------------*/
QueueHandle_t      htQueue        = NULL;
QueueHandle_t      miscQueue      = NULL;
QueueHandle_t      graphQueue     = NULL;
QueueHandle_t      hmiQueue       = NULL;

EventGroupHandle_t initEventGroup   = NULL;
EventGroupHandle_t wifi_event_group = NULL;

TaskHandle_t       sensorReadHandle = NULL;
TaskHandle_t       sdLogHandle      = NULL;
TaskHandle_t       powerReadHandle  = NULL;
TaskHandle_t       hmiHandle        = NULL;
TaskHandle_t       gpioReadHandle   = NULL;

TimerHandle_t      Timer30s         = NULL;

/* Static queue backing for the PSRAM-allocated graph queue */
static StaticQueue_t graphQueueCB;

/*---------------------------------------------------------------------------
 * init_freertos()  – create queues, event groups, software timer
 *--------------------------------------------------------------------------*/
void init_freertos(void)
{
    initEventGroup   = xEventGroupCreate();
    wifi_event_group = xEventGroupCreate();

    /* --- High-throughput queue (internal RAM) --- */
    htQueue = xQueueCreate(HT_QUEUE_SIZE, sizeof(ht_sample_t));
    configASSERT(htQueue);

    /* --- Misc queue (internal RAM, small) --- */
    miscQueue = xQueueCreate(MISC_QUEUE_SIZE, sizeof(misc_sample_t));
    configASSERT(miscQueue);

    /* --- Graph queue (PSRAM, 30 s window) --- */
    size_t graphStorageBytes = GRAPH_QUEUE_SIZE * sizeof(ht_sample_t);
    void  *graphStorage      = heap_caps_malloc(graphStorageBytes, MALLOC_CAP_SPIRAM);
    configASSERT(graphStorage);
    graphQueue = xQueueCreateStatic(GRAPH_QUEUE_SIZE, sizeof(ht_sample_t),
                                    graphStorage, &graphQueueCB);
    configASSERT(graphQueue);

    /* --- HMI queue --- */
    hmiQueue = xQueueCreate(HMI_QUEUE_SIZE, sizeof(HMIState));
    configASSERT(hmiQueue);

    /* --- 15-second one-shot timer (GPIO → HTTP login) --- */
    Timer30s = xTimerCreate("30sTimer",
                            pdMS_TO_TICKS(15000),
                            pdFALSE,
                            (void *)0,
                            Timer30sCallback);
    configASSERT(Timer30s);
}

/*---------------------------------------------------------------------------
 * create_tasks()
 *
 * Core 0: sensor_read_task (prio 4), power_read_task (prio 1)
 * Core 1: sd_log_task (prio 6), hmi_task (prio 2), gpio_read_task (idle+0)
 *--------------------------------------------------------------------------*/
void create_tasks(void)
{
    BaseType_t ok;

    ok = xTaskCreatePinnedToCore(&hmi_task,         "hmi",        2500, NULL,
                                 tskIDLE_PRIORITY + 2, &hmiHandle,      1);
    configASSERT(ok == pdPASS);

    ok = xTaskCreatePinnedToCore(&power_read_task,  "pwr",        3000, NULL,
                                 tskIDLE_PRIORITY + 1, &powerReadHandle, 0);
    configASSERT(ok == pdPASS);

    ok = xTaskCreatePinnedToCore(&sd_log_task,      "sd_log",     8192, NULL,
                                 tskIDLE_PRIORITY + 6, &sdLogHandle,    1);
    configASSERT(ok == pdPASS);

    vTaskDelay(pdMS_TO_TICKS(500));

    ok = xTaskCreatePinnedToCore(&sensor_read_task, "sensor",     4096, NULL,
                                 tskIDLE_PRIORITY + 4, &sensorReadHandle, 0);
    configASSERT(ok == pdPASS);

    ok = xTaskCreatePinnedToCore(&gpio_read_task,   "gpio",       2048, NULL,
                                 tskIDLE_PRIORITY,     &gpioReadHandle,  0);
    configASSERT(ok == pdPASS);
}