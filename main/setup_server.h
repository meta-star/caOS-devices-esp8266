// caOS-devices-esp8266 - caOS Device System for ESP8266 chips
// (c) 2022 Star Inc. (https://starinc.xyz)
// License: MIT

#pragma once

#include "esp_err.h"
#include "esp_http_server.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Start the HTTP setup server on the SoftAP interface.
 * Serves a pairing form at GET / and accepts Wi-Fi credentials at POST /provision.
 *
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t setup_server_start(void);

/**
 * Stop the HTTP setup server.
 */
esp_err_t setup_server_stop(void);

#ifdef __cplusplus
}
#endif
