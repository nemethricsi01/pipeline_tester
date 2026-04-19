/*---------------------------------------------------------------------------
 * sd.c  –  SD card mount + CSV file initialisation
 *--------------------------------------------------------------------------*/
#include "sd.h"

#include "esp_log.h"
#include <string.h>
#include <sys/unistd.h>
#include <sys/stat.h>
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "hmi.h"

#define TAG          "sd"
#define MOUNT_POINT  "/sdcard"

/* SPI pin assignments */
#define PIN_NUM_MISO  13
#define PIN_NUM_MOSI  11
#define PIN_NUM_CLK   12
#define PIN_NUM_CS    10

/* CSV header strings */
#define HT_HEADER   "time,mag_x,mag_y,mag_z,azimuth,adc_voltage\n"
#define MISC_HEADER "time,voltage_V,current_A,power_W,charge_mAh\n"

/*---------------------------------------------------------------------------
 * Ensure a CSV file exists and has a header row.
 * If the file already exists a "power on" marker row is appended.
 *--------------------------------------------------------------------------*/
static void ensure_csv(const char *path, const char *header)
{
    struct stat st;
    bool exists = (stat(path, &st) == 0);

    FILE *f = fopen(path, "a");
    if (!f) {
        ESP_LOGE(TAG, "cannot open %s", path);
        hmi_queue_state(HMI_ERROR);
        return;
    }

    if (!exists) {
        fputs(header, f);
        ESP_LOGI(TAG, "created %s", path);
    } else {
        fputs("# power_on\n", f);      /* session marker */
        ESP_LOGI(TAG, "%s exists, appending", path);
    }
    fclose(f);
}

/*---------------------------------------------------------------------------
 * sd_init()  –  mount SPI SD card, prepare CSV files
 *--------------------------------------------------------------------------*/
void sd_init(void)
{
    esp_err_t ret;

    esp_vfs_fat_sdmmc_mount_config_t mount_cfg = {
        .format_if_mount_failed = false,
        .max_files              = 5,
        .allocation_unit_size   = 32 * 1024,
    };

    sdmmc_host_t host = SDSPI_HOST_DEFAULT();

    spi_bus_config_t bus_cfg = {
        .mosi_io_num     = PIN_NUM_MOSI,
        .miso_io_num     = PIN_NUM_MISO,
        .sclk_io_num     = PIN_NUM_CLK,
        .quadwp_io_num   = -1,
        .quadhd_io_num   = -1,
        .max_transfer_sz = 4000,
    };

    ret = spi_bus_initialize(host.slot, &bus_cfg, SDSPI_DEFAULT_DMA);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SPI bus init failed");
        hmi_queue_state(HMI_ERROR);
        return;
    }

    sdspi_device_config_t slot_cfg = SDSPI_DEVICE_CONFIG_DEFAULT();
    slot_cfg.gpio_cs = PIN_NUM_CS;
    slot_cfg.host_id = host.slot;

    sdmmc_card_t *card;
    ret = esp_vfs_fat_sdspi_mount(MOUNT_POINT, &host, &slot_cfg,
                                  &mount_cfg, &card);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "SD mount failed: %s", esp_err_to_name(ret));
        hmi_queue_state(HMI_ERROR);
        return;
    }
    ESP_LOGI(TAG, "SD card mounted");

    /* Create / verify CSV files */
    ensure_csv(MOUNT_POINT "/ht_data.csv",   HT_HEADER);
    ensure_csv(MOUNT_POINT "/miscdata.csv",  MISC_HEADER);
}
