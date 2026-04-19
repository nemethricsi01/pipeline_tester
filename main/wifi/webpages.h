#ifndef WEBPAGES_H
#define WEBPAGES_H
#include "esp_err.h"
#include "esp_http_server.h"
#include "esp_timer.h"

/* Main dashboard */
esp_err_t get_handler(httpd_req_t *req);
esp_err_t power_handler(httpd_req_t *req);

/* WiFi config */
esp_err_t updateconfig_handler(httpd_req_t *req);
esp_err_t update_apname_handler(httpd_req_t *req);
esp_err_t wifi_config_page_handler(httpd_req_t *req);
esp_err_t config_page_get_handler(httpd_req_t *req);
esp_err_t delete_credential_handler(httpd_req_t *req);

/* Graph / data */
esp_err_t graph_index_handler(httpd_req_t *req);
esp_err_t graph_data_handler(httpd_req_t *req);
esp_err_t power_data_handler(httpd_req_t *req);   /* NEW: /power_data JSON */

/* Static files */
esp_err_t static_file_handler(httpd_req_t *req);
esp_err_t static_css_handler(httpd_req_t *req);

#endif /* WEBPAGES_H */