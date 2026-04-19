#include "qmc6310.h"
#include "esp_log.h"
#include "driver/i2c_master.h"
#include <math.h>
#include <sys/time.h>

#define TAG "QMC6310"

/* Device handle – created in hardware_config.c */
extern i2c_master_dev_handle_t qmc6310_dev_handle;

esp_err_t qmc6310_init(void)
{
    esp_err_t ret;

    /* ---- Initialise QMC6310 ---- */
    uint8_t command2[2] = {0x0b, 0x08};
    ret = i2c_master_transmit(qmc6310_dev_handle, command2, 2, 100);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "reg 0x0B write failed: %s (0x%x)", esp_err_to_name(ret), ret);
        return ret;
    }

    uint8_t command3[2] = {0x0a, 0xFF};
    ret = i2c_master_transmit(qmc6310_dev_handle, command3, 2, 100);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "reg 0x0A write failed: %s (0x%x)", esp_err_to_name(ret), ret);
    } else {
        ESP_LOGI(TAG, "Magnetometer initialized");
    }
    return ret;
}

esp_err_t qmc6310_read(MagnetoData_t *data)
{
    uint8_t magnet_vals[6] = {0x00,0x00};
    int16_t magnet_vals16[3] = {0x00,0x00,0x00};
    uint8_t writeval = 1;
    uint8_t dummy = 0;
    uint8_t status = 9;
    esp_err_t ret;
    ret = i2c_master_transmit_receive(qmc6310_dev_handle, &status, 1, &dummy, 1, 5);
    if(dummy&0x1)
    {
        ret = i2c_master_transmit_receive(qmc6310_dev_handle, &writeval, 1, magnet_vals, 6, 20);
    }
    magnet_vals16[0] = (magnet_vals[1]<<8) | magnet_vals[0];
    magnet_vals16[1] = (magnet_vals[3]<<8) | magnet_vals[2];
    magnet_vals16[2] = (magnet_vals[5]<<8) | magnet_vals[4];
    data->magnet_vals[0] = (float)magnet_vals16[0];
    data->magnet_vals[1] = (float)magnet_vals16[1];
    data->magnet_vals[2] = (float)magnet_vals16[2];
    struct timeval tv;
    gettimeofday(&tv, NULL);
    data->timestamp_ms = (int64_t)tv.tv_sec * 1000LL + tv.tv_usec / 1000;
    return ret;
}

float calculateAzimuth(float x, float y) {
  // Convert magnetic field readings to azimuth angle
  float heading = atan2f(y,x); // atan2 returns the angle in radians
  heading = heading * 180 / M_PI; // Convert radians to degrees

  // Normalize the heading
  if (heading < 0) {
    heading += 360;
  }

  return heading; // In degrees
}