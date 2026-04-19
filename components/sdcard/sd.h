#ifndef SD_H
#define SD_H

#include "esp_err.h"

/**
 * @brief Mount the SD card and create/verify both CSV files with headers.
 *
 * Creates:
 *   /sdcard/ht_data.csv    – high-throughput magnetometer + slave data
 *   /sdcard/miscdata.csv   – INA260 power data (every 10 s)
 */
void sd_init(void);

#endif /* SD_H */