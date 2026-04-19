#include "webpages.h"

#include "wifi_init.h"
#define MIN(a, b) ((a) < (b) ? (a) : (b))



extern wifi_credential_t wifi_credentials[MAX_WIFI_CREDENTIALS];
extern ap_name_t ap_name;

// Helper function to URL-decode a string
void url_decode(char *dst, const char *src) {
    char a, b;
    while (*src) {
        if (*src == '+') {
            *dst++ = ' ';
        } else if (*src == '%' && (a = src[1]) && (b = src[2]) &&
                   isxdigit(a) && isxdigit(b)) {
            if (a >= 'a') a -= 'a' - 'A';
            if (a >= 'A') a -= ('A' - 10);
            else a -= '0';
            
            if (b >= 'a') b -= 'a' - 'A';
            if (b >= 'A') b -= ('A' - 10);
            else b -= '0';
            
            *dst++ = 16 * a + b;
            src += 2;
        } else {
            *dst++ = *src;
        }
        src++;
    }
    *dst = '\0';
}

esp_err_t update_apname_handler(httpd_req_t *req) {
    char buf[512];
    int ret, remaining = req->content_len;
    memset(buf, 0, sizeof(buf));
    char accessp_name[32] = {0}; // Initialize to zero
    
    while (remaining > 0) {
        if ((ret = httpd_req_recv(req, buf, MIN(remaining, sizeof(buf)))) <= 0) {
            if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
                continue;
            }
            return ESP_FAIL;
        }
        remaining -= ret;
    }
    
    char encoded_name[32] = {0};
    if (sscanf(buf, "apname=%31[^&]", encoded_name) != 1) {
        ESP_LOGE("update_apname_handler", "Failed to parse AP name");
        return ESP_FAIL;
    }
    
    // Decode URL-encoded characters
    char decoded_name[32] = {0};
    url_decode(decoded_name, encoded_name);
    
    ESP_LOGI("update_apname_handler", "AP Name: %s", decoded_name);
    
    // Copy the decoded name
    strncpy(ap_name.ap_name, decoded_name, sizeof(ap_name.ap_name) - 1);
    ap_name.ap_name[sizeof(ap_name.ap_name) - 1] = '\0';
    
    save_ap_name();
    
    const char* resp_str = "<html><body><h1>AP Name Updated</h1></body></html>";
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    
    esp_restart();
    return ESP_OK;
}



esp_err_t updateconfig_handler(httpd_req_t *req) {
    char buf[512];
    int ret, remaining = req->content_len;
    memset(buf, 0, sizeof(buf));
    char ssid[32];
    char password[64];
    while (remaining > 0) {
        if ((ret = httpd_req_recv(req, buf, MIN(remaining, sizeof(buf)))) <= 0) {
            if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
                continue;
            }
            return ESP_FAIL;
        }
        remaining -= ret;
    }
    // if(req->content_len < sizeof(buf)) {
    //     buf[req->content_len] = '&';
    // }
    ESP_LOG_BUFFER_HEX("updateconfig_handler", buf, req->content_len+5);

    // Parse received data and update WiFi credentials
    // Assuming data is in the format "ssid0=SSID0&password0=PASSWORD0&ssid1=SSID1&password1=PASSWORD1&..."
    sscanf(buf, "ssid=%31[^&]&password=%63s", ssid,password);
    ESP_LOGI("updateconfig_handler", "SSID: %s, Password: %s", ssid, password);
    char ssidTemp[32];
    char passwordTemp[64];
    wifi_credentials[4] = wifi_credentials[3];
    wifi_credentials[3] = wifi_credentials[2];
    wifi_credentials[2] = wifi_credentials[1];
    wifi_credentials[1] = wifi_credentials[0];
    memcpy(wifi_credentials[0].ssid,ssid,sizeof(ssid));
    memcpy(wifi_credentials[0].password,password,sizeof(password));
    save_wifi_credentials();
    const char* resp_str = "<html><body><h1>WiFi Configuration Updated</h1></body></html>";
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    esp_restart();
    return ESP_OK;
}
esp_err_t config_page_get_handler(httpd_req_t *req) {
    extern const unsigned char wifi_config_html_start[] asm("_binary_wifi_config_html_start");
    extern const unsigned char wifi_config_html_end[] asm("_binary_wifi_config_html_end");
    const size_t wifi_config_html_size = (wifi_config_html_end - wifi_config_html_start);
    char html[wifi_config_html_size + (2048)]; // this contains the html code
    strncpy(html, (const char*)wifi_config_html_start, wifi_config_html_size);
    html[wifi_config_html_size] = '\0';

    // Find the placeholder in the HTML where the WiFi list should be inserted
    const char *placeholder = "<ul id=\"wifi-list\"></ul>";
    char *placeholderIndex = strstr(html, placeholder);

    if (placeholderIndex != NULL) 
    {
    ESP_LOGI("config_page_get_handler", "placeholder found");
    char credList[2048]; // this contains the credentials
    memset(credList, 0, sizeof(credList));
    for (int i = 0; i < MAX_WIFI_CREDENTIALS; i++) 
    {
        // Only add a delete button if there's actually a credential to delete
    if (strlen(wifi_credentials[i].ssid) > 0) {
        char credential[512]; // Increased buffer size for the delete button
        snprintf(credential, sizeof(credential),
                "<li>SSID: <input type='text' name='ssid%d' value='%s' readonly> "
                "Password: <input type='text' name='password%d' value='%s' readonly> "
                "<form action='/deletecred' method='POST' style='display:inline;'>"
                "<input type='hidden' name='index' value='%d'>"
                "<button type='submit'>Delete</button></form></li>",
                i, wifi_credentials[i].ssid, i, wifi_credentials[i].password, i);
        strncat(credList, credential, strlen(credential));
    } else {
        // For empty slots, just display the index
        char credential[64];
        snprintf(credential, sizeof(credential), "<li>Slot %d: Empty</li>", i);
        strncat(credList, credential, strlen(credential));
    }
    }
    //ESP_LOGE("config_page_get_handler", "html: %s", wifiList);
    size_t offset = placeholderIndex - html;
    memmove(html + offset + strlen(credList), html + offset , strlen(html) - offset +1);
    memcpy(html + offset, credList, strlen(credList));
    ESP_LOGE("config_page_get_handler", "html: %s", html);
    //ESP_LOGE("config_page_get_handler", "offset: %d", offset);
    //strncpy(placeholderIndex, wifiList, strlen(wifiList));
    //strncpy(placeholderIndex + strlen(wifiList), placeholderIndex + strlen(placeholder), strlen(html) - offset - strlen(placeholder));
    //html[strlen(html) - strlen(placeholder) + strlen(wifiList)] = '\0';
    }

    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, html, strlen(html));
    
    ESP_LOGI("wifi_config_page_handler", "wifi_config_page_GET");
        return ESP_OK;
}
esp_err_t delete_credential_handler(httpd_req_t *req) {
    char buf[64];
    int ret, remaining = req->content_len;
    int index = -1;
    
    // Receive POST data
    while (remaining > 0) {
        if ((ret = httpd_req_recv(req, buf, MIN(remaining, sizeof(buf)))) <= 0) {
            if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
                continue;
            }
            return ESP_FAIL;
        }
        remaining -= ret;
    }
    
    // Parse the index from the form data
    if (sscanf(buf, "index=%d", &index) != 1 || index < 0 || index >= MAX_WIFI_CREDENTIALS) {
        ESP_LOGE("delete_credential_handler", "Invalid credential index");
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid index");
        return ESP_FAIL;
    }
    
    ESP_LOGI("delete_credential_handler", "Deleting credential at index %d", index);
    
    // Clear the entry at the specified index
    memset(&wifi_credentials[index], 0, sizeof(wifi_credential_t));
    
    // Save the updated credentials
    save_wifi_credentials();
    
    // Send response with redirect
    const char* resp_str = "<html><body><h1>WiFi Credential Deleted</h1>"
                          "<p>Redirecting to configuration page...</p>"
                          "<script>setTimeout(function(){ window.location.href = '/wificonfig'; }, 2000);</script>"
                          "</body></html>";
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, resp_str, HTTPD_RESP_USE_STRLEN);
    
    return ESP_OK;
}