// caOS-devices-esp8266 - caOS Device System for ESP8266 chips
// (c) 2022 Star Inc. (https://starinc.xyz)
// License: MIT

#include <string.h>
#include <stdlib.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_http_server.h"
#include "nvs_flash.h"

#include "setup_server.h"
#include "wifi_sta.h"

static const char *TAG = "setup_server";
static httpd_handle_t s_server = NULL;

/* Simple HTML pairing form */
static const char *PAIRING_PAGE =
    "<!DOCTYPE html><html><head>"
    "<meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'>"
    "<title>caOS Device Pairing</title>"
    "<style>body{font-family:sans-serif;max-width:400px;margin:40px auto;padding:0 16px}"
    "h1{font-size:1.4em}input{width:100%;padding:8px;margin:6px 0;box-sizing:border-box}"
    "button{padding:10px 20px;background:#2196F3;color:#fff;border:none;border-radius:4px;cursor:pointer}"
    ".msg{margin-top:12px;padding:8px;border-radius:4px}</style></head><body>"
    "<h1>caOS Device Pairing</h1>"
    "<form method='POST' action='/provision'>"
    "<label>Wi-Fi SSID</label><input name='ssid' required>"
    "<label>Wi-Fi Password</label><input name='password' type='password'>"
    "<button type='submit'>Connect</button></form>"
    "</body></html>";

static esp_err_t index_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    httpd_resp_send(req, PAIRING_PAGE, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}

/* Parse a simple url-encoded body: ssid=...&password=... */
static void parse_form(const char *body, char *ssid, size_t ssid_len,
                       char *password, size_t pass_len)
{
    ssid[0] = '\0';
    password[0] = '\0';

    const char *p = strstr(body, "ssid=");
    if (p) {
        p += 5;
        const char *amp = strchr(p, '&');
        size_t n = amp ? (size_t)(amp - p) : strlen(p);
        if (n >= ssid_len) n = ssid_len - 1;
        /* URL-decode %XX minimally */
        size_t j = 0;
        for (size_t i = 0; i < n && j < ssid_len - 1; i++) {
            if (p[i] == '%' && i + 2 < n) {
                char hex[3] = {p[i + 1], p[i + 2], '\0'};
                ssid[j++] = (char)strtol(hex, NULL, 16);
                i += 2;
            } else if (p[i] == '+') {
                ssid[j++] = ' ';
            } else {
                ssid[j++] = p[i];
            }
        }
        ssid[j] = '\0';
    }

    p = strstr(body, "password=");
    if (p) {
        p += 9;
        size_t n = strlen(p);
        if (n >= pass_len) n = pass_len - 1;
        size_t j = 0;
        for (size_t i = 0; i < n && j < pass_len - 1; i++) {
            if (p[i] == '%' && i + 2 < n) {
                char hex[3] = {p[i + 1], p[i + 2], '\0'};
                password[j++] = (char)strtol(hex, NULL, 16);
                i += 2;
            } else if (p[i] == '+') {
                password[j++] = ' ';
            } else {
                password[j++] = p[i];
            }
        }
        password[j] = '\0';
    }
}

static esp_err_t provision_handler(httpd_req_t *req)
{
    char body[256] = {0};
    int len = httpd_req_recv(req, body, sizeof(body) - 1);
    if (len <= 0) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Empty body");
        return ESP_FAIL;
    }
    body[len] = '\0';

    char ssid[33] = {0};
    char password[65] = {0};
    parse_form(body, ssid, sizeof(ssid), password, sizeof(password));

    if (ssid[0] == '\0') {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Missing SSID");
        return ESP_FAIL;
    }

    ESP_LOGI(TAG, "Received provisioning: SSID=%s", ssid);

    /* Save to NVS */
    nvs_handle_t nvs;
    esp_err_t err = nvs_open("caos", NVS_READWRITE, &nvs);
    if (err != ESP_OK) {
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "NVS error");
        return ESP_FAIL;
    }
    nvs_set_str(nvs, "sta_ssid", ssid);
    nvs_set_str(nvs, "sta_pass", password);
    nvs_commit(nvs);
    nvs_close(nvs);

    httpd_resp_set_type(req, "text/html");
    httpd_resp_sendstr(req,
        "<!DOCTYPE html><html><head><meta charset='utf-8'>"
        "<meta name='viewport' content='width=device-width,initial-scale=1'></head>"
        "<body style='font-family:sans-serif;max-width:400px;margin:40px auto;text-align:center'>"
        "<h2>Provisioning saved</h2>"
        "<p>The device will now connect to your Wi-Fi network.</p>"
        "</body></html>");

    /* Trigger STA connect in a separate task so the HTTP response can be sent first */
    xTaskCreate([](void *arg) {
        vTaskDelay(pdMS_TO_TICKS(1000));
        ESP_LOGI(TAG, "Starting STA connect after provisioning...");
        wifi_sta_connect();
        vTaskDelete(NULL);
    }, "sta_connect", 4096, NULL, 5, NULL);

    return ESP_OK;
}

esp_err_t setup_server_start(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.max_uri_handlers = 4;
    config.lru_purge_enable = true;

    ESP_LOGI(TAG, "Starting setup server on port %d", config.server_port);
    if (httpd_start(&s_server, &config) != ESP_OK) {
        ESP_LOGE(TAG, "Failed to start HTTP server");
        return ESP_FAIL;
    }

    httpd_uri_t index_uri = {
        .uri = "/", .method = HTTP_GET, .handler = index_handler, .user_ctx = NULL};
    httpd_register_uri_handler(s_server, &index_uri);

    httpd_uri_t prov_uri = {
        .uri = "/provision", .method = HTTP_POST, .handler = provision_handler, .user_ctx = NULL};
    httpd_register_uri_handler(s_server, &prov_uri);

    return ESP_OK;
}

esp_err_t setup_server_stop(void)
{
    if (s_server) {
        httpd_stop(s_server);
        s_server = NULL;
    }
    return ESP_OK;
}
