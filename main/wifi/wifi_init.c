#include "wifi_init.h"
#include "webpages.h"
#include "../freertos/freertos_config.h"


#define EXAMPLE_ESP_WIFI_SSID       "rawhide-logger"
#define EXAMPLE_ESP_WIFI_PASS       "12345678"


#define DEBUG                       0
wifi_credential_t wifi_credentials[MAX_WIFI_CREDENTIALS];
ap_name_t ap_name;


static const char *TAG = "wifi softAP";

void wifi_init_softap(void)
{
    esp_netif_create_default_wifi_ap();

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &wifi_event_handler,
                                                        NULL,
                                                        NULL));

    if(strlen(ap_name.ap_name) == 0)
    {
        strcpy(ap_name.ap_name, EXAMPLE_ESP_WIFI_SSID);
    }                                     
    wifi_config_t wifi_config = {
        .ap = {
            .ssid = EXAMPLE_ESP_WIFI_SSID,
            .ssid_len = strlen(EXAMPLE_ESP_WIFI_SSID),
            .channel = EXAMPLE_ESP_WIFI_CHANNEL,
            .password = EXAMPLE_ESP_WIFI_PASS,
            .max_connection = EXAMPLE_MAX_STA_CONN,
            .authmode = WIFI_AUTH_WPA3_PSK,
            .sae_pwe_h2e = WPA3_SAE_PWE_BOTH,
            .pmf_cfg = {
                    .required = true,
            },
        },
    };


    if (strlen(EXAMPLE_ESP_WIFI_PASS) == 0) {
        wifi_config.ap.authmode = WIFI_AUTH_OPEN;
    }
    // Copy the AP name to the SSID field
    memcpy(wifi_config.ap.ssid, ap_name.ap_name, strlen(ap_name.ap_name));
    wifi_config.ap.ssid_len = strlen(ap_name.ap_name);
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_AP));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_AP, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
    start_webserver(); // Start the web server
}

void wifi_event_handler(void* arg, esp_event_base_t event_base,
                                    int32_t event_id, void* event_data)
{
    if (event_id == WIFI_EVENT_AP_STACONNECTED) 
    {
        wifi_event_ap_staconnected_t* event = (wifi_event_ap_staconnected_t*) event_data;
        ESP_LOGI(TAG, "station "MACSTR" join, AID=%d",MAC2STR(event->mac), event->aid);
    } 
    else if (event_id == WIFI_EVENT_AP_STADISCONNECTED) 
    {
        wifi_event_ap_stadisconnected_t* event = (wifi_event_ap_stadisconnected_t*) event_data;
        ESP_LOGI(TAG, "station "MACSTR" leave, AID=%d",MAC2STR(event->mac), event->aid);
    }
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) 
    {
        esp_wifi_connect();
    } 
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) 
    {
        esp_wifi_connect();
        xEventGroupClearBits(wifi_event_group, CONNECTED_BIT);
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) 
    {
        xEventGroupSetBits(wifi_event_group, CONNECTED_BIT);
    }
}

// Function to start the HTTP server
esp_err_t start_webserver(void) {
    httpd_handle_t server = NULL;
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.stack_size = 8192*2;
    config.max_uri_handlers = 12;

    // Start the HTTP server
    ESP_ERROR_CHECK(httpd_start(&server, &config));

    // Register URI handlers
    httpd_uri_t uri_get = {
        .uri = "/",  // Root URI
        .method = HTTP_GET,
        .handler = get_handler,  // Handler function for GET requests
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server, &uri_get);

    httpd_uri_t config_page_get = {
        .uri = "/wificonfig",  // Root URI
        .method = HTTP_GET,
        .handler = config_page_get_handler,  // Handler function for GET requests
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server, &config_page_get);

    httpd_uri_t graph_index_get = {
        .uri = "/graph",  // Root URI
        .method = HTTP_GET,
        .handler = graph_index_handler,  // Handler function for GET requests
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server, &graph_index_get);

    httpd_uri_t graph_data_get = {
        .uri = "/data",  // Root URI
        .method = HTTP_GET,
        .handler = graph_data_handler,  // Handler function for GET requests
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server, &graph_data_get);

    httpd_uri_t power_data_get = {
        .uri = "/power_data",
        .method = HTTP_GET,
        .handler = power_data_handler,
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server, &power_data_get);


    httpd_uri_t static_file_uri = {
        .uri       = "/static/uplot.js",
        .method    = HTTP_GET,
        .handler   = static_file_handler,
        .user_ctx  = NULL
    };
    esp_err_t err = httpd_register_uri_handler(server, &static_file_uri);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "Failed to register URI handler for static files");
        return err;
    }
    // Add after your existing static_file_uri registration
    httpd_uri_t static_css_uri = {
        .uri       = "/static/uplot.css",
        .method    = HTTP_GET,
        .handler   = static_css_handler,
        .user_ctx  = NULL
    };
    esp_err_t err2 = httpd_register_uri_handler(server, &static_css_uri);
    if (err2 != ESP_OK) {
        ESP_LOGE(TAG, "Failed to register CSS URI handler");
        return err2;
    }

    // httpd_uri_t wifi_config_page_uri = {
    //         .uri       = "/wificonfig",
    //         .method    = HTTP_POST,
    //         .handler   = wifi_config_page_handler,
    //         .user_ctx  = NULL
    //     };
    // httpd_register_uri_handler(server, &wifi_config_page_uri);

    httpd_uri_t uri_power = {
        .uri = "/power",  // Power URI
        .method = HTTP_GET,
        .handler = power_handler,  // Handler function for Power
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server, &uri_power);

    httpd_uri_t updateconfig_uri = {
        .uri       = "/updateconfig",
        .method    = HTTP_POST,
        .handler   = updateconfig_handler,
        .user_ctx  = NULL
    };
    httpd_register_uri_handler(server, &updateconfig_uri);


    httpd_uri_t update_apname_uri = {
        .uri       = "/updateapname",
        .method    = HTTP_POST,
        .handler   = update_apname_handler,
        .user_ctx  = NULL
    };
    httpd_register_uri_handler(server, &update_apname_uri);

    httpd_uri_t delete_cred_uri = {
        .uri       = "/deletecred",
        .method    = HTTP_POST,
        .handler   = delete_credential_handler,
        .user_ctx  = NULL
    };
    esp_err_t reg_result = httpd_register_uri_handler(server, &delete_cred_uri);
    if (reg_result != ESP_OK) {
        ESP_LOGE(TAG, "Failed to register delete_credential_handler: %s", esp_err_to_name(reg_result));
    } else {
        ESP_LOGI(TAG, "Successfully registered /deletecred handler");
    }

    return ESP_OK;
}




void load_wifi_credentials() 
{
    nvs_handle_t nvs_handle;
    ESP_ERROR_CHECK(nvs_open("storage", NVS_READWRITE, &nvs_handle));

    size_t required_size = sizeof(wifi_credentials);
    esp_err_t err = nvs_get_blob(nvs_handle, "wifi_creds", wifi_credentials, &required_size);
    if (err == ESP_ERR_NVS_NOT_FOUND) 
    {
        // Initialize with default values if not found
        ESP_LOGI("wifi","creds are not loaded");
        memset(wifi_credentials, 0, sizeof(wifi_credentials));
    }
    ESP_LOGI("wifi","creds loaded");
    ESP_LOGI("wifi","wifi cred0: %s",wifi_credentials[0].ssid);
    nvs_close(nvs_handle);
}

void load_ap_name() 
{
    nvs_handle_t nvs_handle;
    ESP_ERROR_CHECK(nvs_open("storage", NVS_READWRITE, &nvs_handle));

    size_t required_size = sizeof(ap_name);
    esp_err_t err = nvs_get_blob(nvs_handle, "ap_name", ap_name.ap_name, &required_size);
    if (err == ESP_ERR_NVS_NOT_FOUND) 
    {
        // Initialize with default values if not found
        ESP_LOGI("wifi","ap name is not loaded");
        memset(ap_name.ap_name, 0, sizeof(ap_name.ap_name));
    }
    else
    {
    ESP_LOGI("wifi","ap name loaded");
    ESP_LOGI("wifi","ap name: %s",ap_name.ap_name);
    }
    nvs_close(nvs_handle);
}

void save_wifi_credentials() {
    nvs_handle_t nvs_handle;
    ESP_ERROR_CHECK(nvs_open("storage", NVS_READWRITE, &nvs_handle));
    ESP_ERROR_CHECK(nvs_set_blob(nvs_handle, "wifi_creds", wifi_credentials, sizeof(wifi_credentials)));
    ESP_ERROR_CHECK(nvs_commit(nvs_handle));
    nvs_close(nvs_handle);
}
void save_ap_name() {
    nvs_handle_t nvs_handle;
    ESP_ERROR_CHECK(nvs_open("storage", NVS_READWRITE, &nvs_handle));
    ESP_ERROR_CHECK(nvs_set_blob(nvs_handle, "ap_name", ap_name.ap_name, sizeof( ap_name.ap_name)));
    ESP_ERROR_CHECK(nvs_commit(nvs_handle));
    nvs_close(nvs_handle);
}

void wifi_init_sta(void) {
    // Initialize the TCP/IP stack
    ESP_ERROR_CHECK(esp_netif_init());

    // Create the default event loop
    ESP_ERROR_CHECK(esp_event_loop_create_default());

    // Create the default Wi-Fi station
    esp_netif_create_default_wifi_sta();

    // Initialize the Wi-Fi driver with default configuration
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));

    // Register event handlers for Wi-Fi and IP events
    esp_event_handler_instance_t instance_any_id;
    esp_event_handler_instance_t instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL, &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifi_event_handler, NULL, &instance_got_ip));

    // Load Wi-Fi credentials
    wifi_config_t wifi_config = {0};
    ESP_LOGI("wifi", "loading wifi credentials");

    EventBits_t bits = 0;
    load_wifi_credentials();
    load_ap_name();
    #if DEBUG
    wifi_credentials[4] = (wifi_credential_t){"nemeth_wifi", "75000000"};
    #endif
    // Attempt to connect to each saved Wi-Fi network
    for (int i = 0; i < MAX_WIFI_CREDENTIALS; i++) {
        if (strlen(wifi_credentials[i].ssid) == 0) {
            continue; // Skip empty credentials
        }

        // Copy SSID and password to the Wi-Fi configuration
        strcpy((char*)wifi_config.sta.ssid, wifi_credentials[i].ssid);
        strcpy((char*)wifi_config.sta.password, wifi_credentials[i].password);

        // Set Wi-Fi mode to station
        ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

        // Set the Wi-Fi configuration
        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));

        // Start the Wi-Fi driver
        ESP_ERROR_CHECK(esp_wifi_start());

        // Wait for connection event
        bits = xEventGroupWaitBits(wifi_event_group, CONNECTED_BIT, pdFALSE, pdTRUE, pdMS_TO_TICKS(6000));
        ESP_LOGI("wifi", "connection timeout");
        if (bits & CONNECTED_BIT) {
            ESP_LOGI("wifi", "connected to %s", wifi_credentials[i].ssid);
            break;
        }
    }
    if (bits & CONNECTED_BIT) 
        {
            // Successfully connected to the Wi-Fi network
            ESP_LOGI("wifi", "starting web server");
            start_webserver(); // Start the web server
        } 
        else 
        {
            // Failed to connect to the Wi-Fi network
            ESP_LOGI("wifi", "failed to connect to any network");
            ESP_LOGI("wifi", "starting AP mode");

            // Clean up STA-mode WiFi before switching to AP
            esp_wifi_stop();
            esp_wifi_deinit();

            wifi_init_softap(); // Start the softAP mode
        }
}