// caOS-devices-esp8266 - caOS Device System for ESP8266 chips
// (c) 2022 Star Inc. (https://starinc.xyz)
// License: MIT

#include <stdio.h>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "wifi_ap.h"
#include "setup_server.h"
#include "wifi_sta.h"
#include "caos_client.h"

static const char *TAG = "main";

void app_main(void)
{
    /* 1. Initialize NVS (required for Wi-Fi config storage) */
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    ESP_LOGI(TAG, "NVS initialized");

    /* 2. Start SoftAP hotspot for phone pairing */
    ESP_ERROR_CHECK(wifi_ap_start());
    ESP_LOGI(TAG, "SoftAP ready — connect to '%s' to pair", wifi_ap_get_ssid());

    /* 3. Start the HTTP setup server on the AP */
    ESP_ERROR_CHECK(setup_server_start());
    ESP_LOGI(TAG, "Setup server running at http://192.168.4.1/");

    /* 4. If STA credentials exist (from a previous pairing), connect to upstream Wi-Fi */
    if (wifi_sta_connect() == ESP_OK) {
        ESP_LOGI(TAG, "STA connected — starting cloud client");
        ESP_ERROR_CHECK(caos_client_start_polling());
    } else {
        ESP_LOGI(TAG, "No upstream Wi-Fi configured — waiting for pairing via setup server");
    }
}
