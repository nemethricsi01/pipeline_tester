/*---------------------------------------------------------------------------
 * i2c_slave_reader.c – reads ADC voltage + GNSS UTC from external MCU slave
 *--------------------------------------------------------------------------*/
#include "i2c_slave_reader.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "esp_timer.h"
#include <string.h>

#define TAG "i2c_slave"

/* Device handle – created in hardware_config.c */
extern i2c_master_dev_handle_t i2c_slave_dev_handle;

esp_err_t i2c_slave_reader_read(i2c_slave_data_t *out)
{
    if (out == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t buf[I2C_SLAVE_DATA_LEN];
    uint8_t reg = I2C_SLAVE_REG_ADC;

    /* Write register address, repeated-start, then read 15 bytes */
    esp_err_t ret = i2c_master_transmit_receive(i2c_slave_dev_handle,
                                                &reg, 1,
                                                buf, I2C_SLAVE_DATA_LEN,
                                                20);
    if (ret != ESP_OK) {
        /* Throttle: warn at most once per second */
        static int64_t last_warn_us = 0;
        static uint32_t suppressed  = 0;
        int64_t now = esp_timer_get_time();
        if (now - last_warn_us > 1000000) {
            ESP_LOGW(TAG, "I2C slave read failed: %s (suppressed %lu)",
                     esp_err_to_name(ret), (unsigned long)suppressed);
            last_warn_us = now;
            suppressed   = 0;
        } else {
            suppressed++;
        }
        return ret;
    }

    /* Parse – little-endian float */
    memcpy(&out->adc_voltage, &buf[0], sizeof(float));
    memcpy(out->gnss_time, &buf[4], I2C_SLAVE_GNSS_LEN);
    out->gnss_time[I2C_SLAVE_GNSS_LEN - 1] = '\0';  /* safety null */

    return ESP_OK;
}
