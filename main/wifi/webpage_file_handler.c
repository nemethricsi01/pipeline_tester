#include "webpages.h"
#include "uplot.h"
#include "esp_log.h"


esp_err_t static_file_handler(httpd_req_t *req)
{
    
    const char *filepath = req->uri + 1; // Skip the leading '/'
    ESP_LOGI("static_file_handler", "Request for file:%s", filepath);
    // Serve the JavaScript file from the C array
    if (strcmp(filepath, "static/uplot.js") == 0) {
        httpd_resp_set_type(req, "application/javascript");
        httpd_resp_send(req, (const char *)uplot_src, uplot_src_len);
        return ESP_OK;
    }

    // Handle other files (if any)
    // ...

    httpd_resp_send_404(req);
    return ESP_FAIL;
}

esp_err_t static_css_handler(httpd_req_t *req)
{
    const char *filepath = req->uri + 1; // Skip the leading '/'
    ESP_LOGI("static_css_handler", "Request for file:%s", filepath);
    
    // Serve the CSS file from the C array
    if (strcmp(filepath, "static/uplot.css") == 0) {
        httpd_resp_set_type(req, "text/css");
        httpd_resp_send(req, (const char *)uplot_css, uplot_css_len);
        return ESP_OK;
    }

    // Handle other files (if any)
    // ...

    httpd_resp_send_404(req);
    return ESP_FAIL;
}