#ifndef HARDWARE_CONFIG_H
#define HARDWARE_CONFIG_H

#include "esp_err.h"
#include "driver/i2c_master.h"

/*---------------------------------------------------------------------------
 * I2C bus 1 – Magnetometer (QMC6310)
 *--------------------------------------------------------------------------*/
#define I2C_MAGNET_SCL_IO           17
#define I2C_MAGNET_SDA_IO           18
#define I2C_MAGNET_NUM              I2C_NUM_1
#define I2C_MAGNET_FREQ_HZ          100000      /* 100 kHz (safe default) */

/*---------------------------------------------------------------------------
 * I2C bus 0 – INA260 power monitor + RPi I2C slave
 *--------------------------------------------------------------------------*/
#define I2C_INA_SCL_IO              16
#define I2C_INA_SDA_IO              15
#define I2C_INA_NUM                 I2C_NUM_0
#define I2C_INA_FREQ_HZ             400000

/*---------------------------------------------------------------------------
 * Shared new-driver handles  (I2C bus 1)
 *--------------------------------------------------------------------------*/
extern i2c_master_bus_handle_t i2c1_bus_handle;
extern i2c_master_dev_handle_t qmc6310_dev_handle;
extern i2c_master_dev_handle_t i2c_slave_dev_handle;

/*---------------------------------------------------------------------------
 * Shared new-driver handles  (I2C bus 0)
 *--------------------------------------------------------------------------*/
extern i2c_master_bus_handle_t i2c0_bus_handle;
extern i2c_master_dev_handle_t ina260_dev_handle;

/*---------------------------------------------------------------------------
 * Public API
 *--------------------------------------------------------------------------*/
esp_err_t i2c_magneto_init(void);   /* new driver: creates bus 1 + QMC6310 handle    */
esp_err_t i2c_ina_init(void);       /* new driver: creates bus 0 + INA260 + RPi slave */
void      magneto_timer_init(void);
void      nvs_init(void);

#endif /* HARDWARE_CONFIG_H */