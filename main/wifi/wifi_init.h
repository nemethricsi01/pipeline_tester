#ifndef WIFI_INIT_H
#define WIFI_INIT_H
#include "esp_mac.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "nvs_flash.h"
#include "lwip/err.h"
#include "lwip/sys.h"
#include "esp_http_server.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "esp_err.h"

#define EXAMPLE_ESP_WIFI_CHANNEL    1
#define EXAMPLE_MAX_STA_CONN        4
#define MAX_WIFI_CREDENTIALS        5
#define MAX_AP_NAME_LENGTH          32

typedef struct {
    char ssid[32];
    char password[64];
} wifi_credential_t;

typedef struct {
    char ap_name[MAX_AP_NAME_LENGTH];
} ap_name_t;


void wifi_init_softap(void);
void wifi_event_handler(void* arg, esp_event_base_t event_base,
                                    int32_t event_id, void* event_data);
esp_err_t start_webserver(void);

void load_wifi_credentials();
void save_wifi_credentials();
void load_ap_name();
void save_ap_name();
void wifi_init_sta(void);

#endif // WIFI_INIT_H