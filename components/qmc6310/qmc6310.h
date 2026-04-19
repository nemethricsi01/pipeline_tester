#ifndef QMC6310_H
#define QMC6310_H
#include "esp_err.h"
#include "stdint.h"


typedef struct {
    int64_t timestamp_ms; // UTC milliseconds since midnight
    float magnet_vals[3]; // Magnetometer data for 3 axes x, y, z
} MagnetoData_t;

esp_err_t qmc6310_init(void);
/**
 * Reads magnet values from QMC6310 sensor, time from esp_timer and stores them in the provided data structure.
 *
 * @param data Pointer to the data structure where the magnet values and timestamp will be stored.
 * @return esp_err_t Returns ESP_OK if the magnet values are successfully read, otherwise returns an error code.
 */
esp_err_t qmc6310_read(MagnetoData_t *data);

float calculateAzimuth(float x, float y);

#endif // QMC6310_H