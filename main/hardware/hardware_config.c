#include "hardware_config.h"
#include "driver/i2c_master.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "driver/gptimer.h"
#include "esp_timer.h"
#include "nvs_flash.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

extern bool timer_group_isr_callback(gptimer_handle_t timer, const gptimer_alarm_event_data_t *edata, void *user_ctx);

/*---------------------------------------------------------------------------
 * Shared new-driver handles  (I2C bus 1)
 *--------------------------------------------------------------------------*/
i2c_master_bus_handle_t  i2c1_bus_handle      = NULL;
i2c_master_dev_handle_t  qmc6310_dev_handle   = NULL;
i2c_master_dev_handle_t  i2c_slave_dev_handle = NULL;

/*---------------------------------------------------------------------------
 * Shared new-driver handles  (I2C bus 0)
 *--------------------------------------------------------------------------*/
i2c_master_bus_handle_t  i2c0_bus_handle      = NULL;
i2c_master_dev_handle_t  ina260_dev_handle    = NULL;

/*---------------------------------------------------------------------------
 * i2c_magneto_init  –  new I2C master driver on bus 1
 *--------------------------------------------------------------------------*/
esp_err_t i2c_magneto_init(void)
{
    /* Create master bus */
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = I2C_MAGNET_NUM,
        .sda_io_num = I2C_MAGNET_SDA_IO,
        .scl_io_num = I2C_MAGNET_SCL_IO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &i2c1_bus_handle));

    /* Add QMC6310 device (addr 0x1C) */
    i2c_device_config_t qmc_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = 0x1C,
        .scl_speed_hz = I2C_MAGNET_FREQ_HZ,
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(i2c1_bus_handle, &qmc_cfg, &qmc6310_dev_handle));

    /* Probe QMC6310 */
    esp_err_t ret = i2c_master_probe(i2c1_bus_handle, 0x1C, pdMS_TO_TICKS(100));
    if (ret == ESP_OK) {
        ESP_LOGI("hw", "QMC6310 found at 0x1C");
    } else {
        ESP_LOGE("hw", "QMC6310 NOT found at 0x1C: %s", esp_err_to_name(ret));
    }

    return ESP_OK;
}


esp_err_t i2c_ina_init(void)
{
    /* 1. Create master bus on I2C port 0 */
    i2c_master_bus_config_t bus_cfg = {
        .i2c_port = I2C_INA_NUM,
        .sda_io_num = I2C_INA_SDA_IO,
        .scl_io_num = I2C_INA_SCL_IO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&bus_cfg, &i2c0_bus_handle));
    ESP_LOGI("hw", "I2C0 master bus created");

    /* 2. Add INA260 device (addr 0x40) */
    i2c_device_config_t ina_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = 0x40,
        .scl_speed_hz = I2C_INA_FREQ_HZ,
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(i2c0_bus_handle, &ina_cfg, &ina260_dev_handle));
    ESP_LOGI("hw", "INA260 device added at 0x40");

    /* 3. Add Raspberry Pi Pico 2 I2C slave (addr 0x20) */
    i2c_device_config_t slave_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = 0x20,
        .scl_speed_hz = 100000,     /* 100 kHz – safer for Pico slave */
    };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(i2c0_bus_handle, &slave_cfg, &i2c_slave_dev_handle));
    ESP_LOGI("hw", "RPi I2C slave added at 0x20");

    return ESP_OK;
}


void magneto_timer_init()
{
    gptimer_handle_t gptimer = NULL;
    gptimer_config_t timer_config = {
        .clk_src = GPTIMER_CLK_SRC_DEFAULT,
        .direction = GPTIMER_COUNT_UP,
        .resolution_hz = 1 * 1000 * 1000, // 1MHz, 1 tick = 1us
    };
    ESP_ERROR_CHECK(gptimer_new_timer(&timer_config, &gptimer));
    gptimer_alarm_config_t alarm_config = {
            .reload_count = 0,
            .alarm_count = 5000, // 220Hz
            .flags.auto_reload_on_alarm = true,
    };
    gptimer_set_alarm_action(gptimer,&alarm_config);
    vTaskDelay(100 / portTICK_PERIOD_MS);
    gptimer_event_callbacks_t callbacks = {
            .on_alarm = timer_group_isr_callback
    };
    gptimer_register_event_callbacks(gptimer, &callbacks, NULL);
    gptimer_enable(gptimer);
    gptimer_start(gptimer);
}

void nvs_init()
{
    // Initialize NVS
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
      ESP_ERROR_CHECK(nvs_flash_erase());
      ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
}