#ifndef DATA_PROCESS_H
#define DATA_PROCESS_H

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

/*---------------------------------------------------------------------------
 * Shared time helpers
 *
 * All timestamps are UTC milliseconds since midnight, derived from
 * gettimeofday() (system clock synced to GNSS every 30 s).
 * Resolution: 1 ms  –  sufficient for 200 Hz sampling.
 *--------------------------------------------------------------------------*/
#define TIME_STR_LEN 13  /* "HH:MM:SS.mmm\0" */

/** Format ms-since-midnight into "HH:MM:SS.mmm" */
static inline void timestamp_ms_to_timestr(int64_t ms, char *buf, size_t len)
{
    int total_s = (int)((ms / 1000) % 86400);
    int h  = total_s / 3600;
    int m  = (total_s % 3600) / 60;
    int s  = total_s % 60;
    int ml = (int)(ms % 1000);
    snprintf(buf, len, "%02d:%02d:%02d.%03d", h, m, s, ml);
}

/*---------------------------------------------------------------------------
 * High-throughput sample  (200 Hz → ht_data.csv + graph)
 *
 * Fields logged per sample:
 *   timestamp_ms  – UTC milliseconds since midnight (synced to GNSS)
 *   mag_x/y/z     – QMC6310 magnetometer (µT)
 *   azimuth       – derived heading (degrees)
 *   adc_voltage   – voltage from I2C slave ADC (V)
 *--------------------------------------------------------------------------*/
typedef struct {
    int64_t  timestamp_ms;
    float    mag_x;
    float    mag_y;
    float    mag_z;
    float    azimuth;
    float    adc_voltage;
} ht_sample_t;

/*---------------------------------------------------------------------------
 * Misc / slow sample  (every 10 s → miscdata.csv)
 *--------------------------------------------------------------------------*/
typedef struct {
    int64_t  timestamp_ms;
    float    ina_voltage;     /* V  */
    float    ina_current;     /* A  */
    float    ina_power;       /* W  */
    float    charge_mAh;      /* mAh cumulative */
} misc_sample_t;

#endif /* DATA_PROCESS_H */