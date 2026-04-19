#include "webpages.h"

extern float g_ina_voltage, g_ina_power, g_charge_mAh;

esp_err_t get_handler(httpd_req_t *req) {
    char resp_str[512];
    snprintf(resp_str, sizeof(resp_str),
         "<html>"
         "<head>"
         "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
         "<meta http-equiv=\"refresh\" content=\"2\">"
         "<style>"
         "body { font-family: Arial, sans-serif; text-align: center; padding: 20px; }"
         "h1 { font-size: 1.5em; }"
         "button { font-size: 1em; padding: 10px 20px; margin: 10px; }"
         "</style>"
         "</head>"
         "<body>"
         "<h1>V=%.2f  P=%.3f W  Q=%.2f mAh</h1>"
         "<button onclick=\"location.href='/wificonfig'\">Wifi config</button>"
         "<button onclick=\"location.href='/graph'\">Graph</button>"
         "</body>"
         "</html>", g_ina_voltage, g_ina_power, g_charge_mAh);

    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

esp_err_t power_handler(httpd_req_t *req) {
    const char* resp_str = "<html><body><h1>Power Page</h1></body></html>";
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}