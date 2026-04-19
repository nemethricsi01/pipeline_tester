/*---------------------------------------------------------------------------
 * i2c_slave_reader – driver for an external MCU I2C slave
 *
 * Slave address : 0x20 (7-bit)
 * Bus           : I2C1 (shared with QMC6310 magnetometer)
 *
 * Register map (15 bytes, read-only):
 *   0x00–0x03  ADC voltage   float32 little-endian  (V)
 *   0x04–0x0E  GNSS UTC time "HH:MM:SS\0"  (11 bytes, null-padded)
 *--------------------------------------------------------------------------*/
#ifndef I2C_SLAVE_READER_H
#define I2C_SLAVE_READER_H

#include "esp_err.h"
#include <stdint.h>

#define I2C_SLAVE_MCU_ADDR      0x20
#define I2C_SLAVE_REG_ADC       0x00
#define I2C_SLAVE_REG_GNSS      0x04
#define I2C_SLAVE_DATA_LEN      15      /* total bytes to read */
#define I2C_SLAVE_GNSS_LEN      11      /* "HH:MM:SS\0" */

typedef struct {
    float   adc_voltage;
    char    gnss_time[I2C_SLAVE_GNSS_LEN];
} i2c_slave_data_t;

/**
 * @brief Read all registers from the I2C slave in one burst.
 *
 * @param[out] out  Parsed result
 * @return ESP_OK on success
 */
esp_err_t i2c_slave_reader_read(i2c_slave_data_t *out);

#endif /* I2C_SLAVE_READER_H */
