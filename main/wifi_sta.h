// caOS-devices-esp8266 - caOS Device System for ESP8266 chips
// (c) 2022 Star Inc. (https://starinc.xyz)
// License: MIT

#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define WIFI_STA_STATE_OK           0
#define WIFI_STA_STATE_CONNECTING   1
#define WIFI_STA_STATE_DISCONNECTED 2
#define WIFI_STA_STATE_ERROR        3

/**
 * Connect the STA interface to an upstream Wi-Fi router.
 * Credentials are read from NVS (set by the setup server after pairing).
 *
 * @return ESP_OK if connection sequence started successfully
 */
esp_err_t wifi_sta_connect(void);

/**
 * Get the current STA connection state.
 *
 * @return WIFI_STA_STATE_OK if connected, other codes otherwise
 */
int wifi_sta_get_state(void);

#ifdef __cplusplus
}
#endif
