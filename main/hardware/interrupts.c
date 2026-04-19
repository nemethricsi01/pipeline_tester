#include "interrupts.h"
#include "../freertos/freertos_config.h"

/*---------------------------------------------------------------------------
 * 200-Hz GP-timer ISR  – wakes sensor_read_task via task notification
 *--------------------------------------------------------------------------*/
bool timer_group_isr_callback(gptimer_handle_t timer,
                              const gptimer_alarm_event_data_t *edata,
                              void *user_ctx)
{
    BaseType_t woken = pdFALSE;
    vTaskNotifyGiveFromISR(sensorReadHandle, &woken);
    portYIELD_FROM_ISR(woken);
    return (woken == pdTRUE);
}