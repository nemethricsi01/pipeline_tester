#include "hmi.h"
#include "esp_log.h"
#include "led_strip.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/event_groups.h"

/* Bits and handles from application – declared in freertos_config.h */
extern EventGroupHandle_t initEventGroup;
extern QueueHandle_t      hmiQueue;
#define INA260_INIT_BIT   BIT0
#define MAGNETO_INIT_BIT  BIT1



#define USE_LED_STRIP 1

#ifdef USE_LED_STRIP

#define LED_STRIP_LENGTH 1
#define LED_STRIP_RMT_INTR_NUM 19
#define LED_STRIP_RMT_CHANNEL RMT_CHANNEL_0
#define LED_STRIP_GPIO 48


static led_strip_handle_t led_strip;

void hmi_led_init()
{
    led_strip_config_t strip_config = {
        .strip_gpio_num = LED_STRIP_GPIO,
        .max_leds = 1, // at least one LED on board
    };
    led_strip_rmt_config_t rmt_config = {
        .resolution_hz = 10 * 1000 * 1000, // 10MHz
    };
    ESP_ERROR_CHECK(led_strip_new_rmt_device(&strip_config, &rmt_config, &led_strip));
    /* Set all LED off to clear all pixels */
    led_strip_clear(led_strip);
    led_strip_refresh(led_strip);
}
#endif



static HMIState current_state = HMI_INIT; // Default state


#ifdef USE_LED_STRIP
extern QueueHandle_t hmiQueue;  
void hmi_queue_state(HMIState state)
{
    // ESP_LOGI("HMI", "Queue len %d", uxQueueMessagesWaiting(hmiQueue));
    xQueueSend(hmiQueue, &state, 0);
}
void hmi_wait_for_init()
{
    EventBits_t returnedBits;
    returnedBits = xEventGroupWaitBits(initEventGroup,
                                            INA260_INIT_BIT | MAGNETO_INIT_BIT,
                                            pdTRUE,
                                            pdTRUE,
                                            pdMS_TO_TICKS(4000));
    if((returnedBits & (INA260_INIT_BIT | MAGNETO_INIT_BIT)) == (INA260_INIT_BIT | MAGNETO_INIT_BIT))
    {
        hmi_queue_state(HMI_OK);
    }
    else
    {
        hmi_queue_state(HMI_ERROR);
    }
}
void hmi_setstate(HMIState state) 
{
    current_state = state;
    //ESP_LOGI("HMI", "Setting state to %d", state);
    switch (state) {
        case HMI_INIT:
            led_strip_set_pixel(led_strip, 0, 0, 0, 32);
            led_strip_refresh(led_strip);
            break;
        case HMI_SAVE:
            led_strip_set_pixel(led_strip, 0, 32, 0, 0);
            led_strip_refresh(led_strip);
            break;
        case HMI_OK:
            led_strip_set_pixel(led_strip, 0, 0, 32, 0);
            led_strip_refresh(led_strip);
            break;
        case HMI_ERROR:
            led_strip_set_pixel(led_strip, 0, 32, 0, 32);
            led_strip_refresh(led_strip);
            break;
    }

}
#endif 
HMIState hmi_getstate()
{
    return current_state;
}