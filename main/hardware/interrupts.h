#ifndef INTERRUPTS_H
#define INTERRUPTS_H
#include "driver/gptimer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"


bool timer_group_isr_callback(gptimer_handle_t timer, const gptimer_alarm_event_data_t *edata, void *user_ctx);
bool IRAM_ATTR gpio_isr_handler(void* arg);


#endif // INTERRUPTS_H