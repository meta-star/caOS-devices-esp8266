// caOS-devices-esp8266 - caOS Device System for ESP8266 chips
// (c) 2022 Star Inc. (https://starinc.xyz)
// License: MIT

#include <string.h>
#include <stdlib.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_http_client.h"
#include "esp_log.h"
#include "esp_crt_bundle.h"
#include "driver/gpio.h"
#include "cJSON.h"

#include "caos_client.h"
#include "wifi_sta.h"

static const char *TAG = "caos_client";

/* ---- Cloud API configuration (override via sdkconfig) ---- */
#ifndef CONFIG_CAOS_API_URL
#define CONFIG_CAOS_API_URL "https://client.startw.cf/metastar_caos/cloud/automate/state"
#endif
#ifndef CONFIG_CAOS_API_TOKEN
#define CONFIG_CAOS_API_TOKEN ""
#endif
#ifndef CONFIG_CAOS_POLL_INTERVAL_MS
#define CONFIG_CAOS_POLL_INTERVAL_MS 5000
#endif
#ifndef CONFIG_CAOS_RELAY_GPIO
#define CONFIG_CAOS_RELAY_GPIO 2
#endif

#define USER_AGENT "startw-caos device v2.0"

/* ---- HTTP event handler: accumulate response body ---- */
typedef struct {
    char  *buffer;
    size_t len;
} http_response_t;

static esp_err_t _http_event_handler(esp_http_client_event_t *evt)
{
    if (evt->event_id == HTTP_EVENT_ON_DATA) {
        http_response_t *resp = (http_response_t *)evt->user_data;
        if (resp->buffer == NULL) {
            resp->buffer = malloc(evt->data_len + 1);
            resp->len = 0;
        } else {
            resp->buffer = realloc(resp->buffer, resp->len + evt->data_len + 1);
        }
        memcpy(resp->buffer + resp->len, evt->data, evt->data_len);
        resp->len += evt->data_len;
        resp->buffer[resp->len] = '\0';
    }
    return ESP_OK;
}

/* ---- GPIO relay control ---- */
static void relay_init(void)
{
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << CONFIG_CAOS_RELAY_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);
    gpio_set_level(CONFIG_CAOS_RELAY_GPIO, 0);
    ESP_LOGI(TAG, "Relay GPIO %d initialized (LOW)", CONFIG_CAOS_RELAY_GPIO);
}

static void relay_set(int on)
{
    gpio_set_level(CONFIG_CAOS_RELAY_GPIO, on ? 1 : 0);
    ESP_LOGI(TAG, "Relay -> %s", on ? "ON" : "OFF");
}

/* ---- Cloud polling (ported from Arduino LED.ino / FAN.ino) ---- */
static void poll_cloud(void)
{
    http_response_t resp = {0};

    esp_http_client_config_t config = {
        .url = CONFIG_CAOS_API_URL,
        .port = 443,
        .transport_type = HTTP_TRANSPORT_OVER_SSL,
        .event_handler = _http_event_handler,
        .user_data = &resp,
        .crt_bundle_attach = esp_crt_bundle_attach,
        .timeout_ms = 30000,
    };

    esp_http_client_handle_t client = esp_http_client_init(&config);
    esp_http_client_set_header(client, "User-Agent", USER_AGENT);
    esp_http_client_set_header(client, "CAOS", CONFIG_CAOS_API_TOKEN);

    esp_err_t err = esp_http_client_perform(client);
    if (err == ESP_OK) {
        int status = esp_http_client_get_status_code(client);
        ESP_LOGI(TAG, "HTTP GET status=%d, len=%d", status, (int)resp.len);

        if (status == 200 && resp.buffer != NULL) {
            cJSON *root = cJSON_Parse(resp.buffer);
            if (root) {
                cJSON *msg = cJSON_GetObjectItem(root, "message");
                if (cJSON_IsString(msg) && msg->valuestring) {
                    ESP_LOGI(TAG, "Cloud says: %s", msg->valuestring);
                    if (strcmp(msg->valuestring, "ON") == 0) {
                        relay_set(1);
                    } else if (strcmp(msg->valuestring, "OFF") == 0) {
                        relay_set(0);
                    }
                }
                cJSON_Delete(root);
            } else {
                ESP_LOGW(TAG, "Failed to parse JSON response");
            }
        }
    } else {
        ESP_LOGE(TAG, "HTTP request failed: %s", esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
    free(resp.buffer);
}

static void polling_task(void *arg)
{
    while (1) {
        if (wifi_sta_get_state() == WIFI_STA_STATE_OK) {
            poll_cloud();
        } else {
            ESP_LOGW(TAG, "Wi-Fi not connected, skipping poll");
        }
        vTaskDelay(pdMS_TO_TICKS(CONFIG_CAOS_POLL_INTERVAL_MS));
    }
}

/* ---- Public API ---- */

int caos_client_get_state(void)
{
    if (wifi_sta_get_state() != WIFI_STA_STATE_OK)
        return CAOS_CLIENT_STATE_NETWORK_ERROR;
    return CAOS_CLIENT_STATE_ONLINE;
}

caos_client_device_profile_t *caos_client_get_device_profile(void)
{
    caos_client_device_profile_t *profile = malloc(sizeof(caos_client_device_profile_t));
    profile->device_name = strdup("ESP8266");
    return profile;
}

esp_err_t caos_client_start_polling(void)
{
    relay_init();
    BaseType_t ok = xTaskCreate(polling_task, "caos_poll", 8192, NULL, 5, NULL);
    if (ok != pdPASS) {
        ESP_LOGE(TAG, "Failed to create polling task");
        return ESP_FAIL;
    }
    ESP_LOGI(TAG, "Polling task started (interval=%dms)", CONFIG_CAOS_POLL_INTERVAL_MS);
    return ESP_OK;
}
