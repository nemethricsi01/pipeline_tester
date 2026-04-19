#include "esp_http_client.h"
#include "http.h"
#include "esp_log.h"
#include "esp_tls.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "esp_heap_caps.h"

#define HTTP_EVENT_BIT_ON_DATA (1 << 0)

static const char *TAG = "HTTP";

static EventGroupHandle_t http_event_group;
// Event handler function
static esp_err_t event_handler(esp_http_client_event_t *evt)
{
    switch (evt->event_id)
    {
        case HTTP_EVENT_ERROR:
            ESP_LOGE(TAG, "HTTP_EVENT_ERROR");
            break;
        case HTTP_EVENT_ON_CONNECTED:
            ESP_LOGI(TAG, "HTTP_EVENT_ON_CONNECTED");
            break;
        case HTTP_EVENT_HEADER_SENT:
            ESP_LOGI(TAG, "HTTP_EVENT_HEADER_SENT");
            break;
        case HTTP_EVENT_ON_HEADER:
            ESP_LOGI(TAG, "HTTP_EVENT_ON_HEADER, key=%s, value=%s", evt->header_key, evt->header_value);
            break;
        case HTTP_EVENT_ON_DATA:
            xEventGroupSetBits(http_event_group, HTTP_EVENT_BIT_ON_DATA);
            break;
        case HTTP_EVENT_ON_FINISH:
            ESP_LOGI(TAG, "HTTP_EVENT_ON_FINISH");
            break;
        case HTTP_EVENT_DISCONNECTED:
            ESP_LOGI(TAG, "HTTP_EVENT_DISCONNECTED");
            break;
        case HTTP_EVENT_REDIRECT:
            ESP_LOGI(TAG, "HTTP_EVENT_ON_REDIRECT");
            break;
        default:
            break;
    }
    return ESP_OK;
}


// Root CA certificate for server verification
extern const char server_root_cert_pem_start[] asm("_binary_server_root_cert_pem_start");
extern const char server_root_cert_pem_end[] asm("_binary_server_root_cert_pem_end");


void http_login()
{
    http_event_group = xEventGroupCreate();
    if (http_event_group == NULL) {
        ESP_LOGE(TAG, "Failed to create event group");
    }


    char *json_data = "{\"userName\": \"bence\",\"password\": \"kiscica\"}";

    esp_err_t err;
    esp_http_client_config_t config = 
    {
        .url = "https://test.api.rawhide-web.leafsoft.hu/auth/login",
        .method = HTTP_METHOD_POST,
        .transport_type = HTTP_TRANSPORT_OVER_SSL,
        .cert_pem = server_root_cert_pem_start,
        .cert_len = server_root_cert_pem_end - server_root_cert_pem_start,
        .timeout_ms = 20000,
        .event_handler = event_handler
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL) 
    {
        ESP_LOGE(TAG, "Failed to initialize HTTP client");
        return;
    }
    err = esp_http_client_set_header(client, "Content-Type", "application/json");// Set the content type to JSON 
    err = esp_http_client_set_post_field(client, json_data, strlen(json_data));
    if (err != ESP_OK) 
    {
        ESP_LOGE(TAG, "Failed to set post field: %s", esp_err_to_name(err));
        goto cleanup;
    }

    err = esp_http_client_perform(client);
    if (err != ESP_OK) 
    {
        ESP_LOGE(TAG, "HTTP PATCH request failed: %s", esp_err_to_name(err));
        goto cleanup;
    }
    (void)xEventGroupWaitBits(http_event_group,
                             HTTP_EVENT_BIT_ON_DATA,
                             pdTRUE,  // Clear bits on exit
                             pdFALSE, // Wait for any bit
                             pdMS_TO_TICKS(10000)); // Wait for 10s
    ESP_LOGI(TAG, "GOT TOKEN");
    vTaskDelay(1000 / portTICK_PERIOD_MS);
    http_send_data();
cleanup:
    esp_http_client_cleanup(client);
}
/*---------------------------------------------------------------------------
 * http_send_data()  –  TODO: rework for new data pipeline.
 * The old serverQueue has been removed.  This is a stub.
 *--------------------------------------------------------------------------*/
void http_send_data(void)
{
    ESP_LOGW(TAG, "http_send_data: not yet migrated to new pipeline");
}