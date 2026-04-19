#ifndef FREERTOS_CONFIG_APP_H
#define FREERTOS_CONFIG_APP_H

#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/event_groups.h"

#include "dataProcess.h"

/*---------------------------------------------------------------------------
 * Init synchronisation bits
 *--------------------------------------------------------------------------*/
#define INA260_INIT_BIT     BIT0
#define MAGNETO_INIT_BIT    BIT1
#define SLAVE_INIT_BIT      BIT2
#define SD_INIT_BIT         BIT3
#define CONNECTED_BIT       BIT4

/*---------------------------------------------------------------------------
 * Queue sizes
 *--------------------------------------------------------------------------*/
#define HT_QUEUE_SIZE       1500     /* high-throughput: 200 Hz × ~7.5 s buffer  */
#define HT_BATCH_SIZE       1000     /* flush to SD when this many are pending   */
#define MISC_QUEUE_SIZE     64       /* misc: one sample every 10 s              */
#define GRAPH_QUEUE_SIZE    6000     /* 30 s × 200 Hz  (PSRAM)                   */
#define HMI_QUEUE_SIZE      10

/*---------------------------------------------------------------------------
 * Shared handles  (defined in freertos_config.c)
 *--------------------------------------------------------------------------*/
extern QueueHandle_t      htQueue;       /* ht_sample_t   → SD + graph         */
extern QueueHandle_t      miscQueue;     /* misc_sample_t → SD                 */
extern QueueHandle_t      graphQueue;    /* ht_sample_t   → web graph (PSRAM)  */
extern QueueHandle_t      hmiQueue;      /* HMIState                           */

extern EventGroupHandle_t initEventGroup;
extern EventGroupHandle_t wifi_event_group;

extern TaskHandle_t       sensorReadHandle;
extern TaskHandle_t       sdLogHandle;
extern TaskHandle_t       powerReadHandle;
extern TaskHandle_t       hmiHandle;
extern TaskHandle_t       gpioReadHandle;

/*---------------------------------------------------------------------------
 * Public API
 *--------------------------------------------------------------------------*/
void init_freertos(void);
void create_tasks(void);

/* Task entry points */
void sensor_read_task(void *pvParameters);
void sd_log_task(void *pvParameters);
void power_read_task(void *pvParameters);
void hmi_task(void *pvParameters);
void gpio_read_task(void *pvParameters);
extern void Timer30sCallback(TimerHandle_t xTimer);

#endif /* FREERTOS_CONFIG_APP_H */