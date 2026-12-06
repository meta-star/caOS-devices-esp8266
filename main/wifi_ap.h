// caOS-devices-esp8266 - caOS Device System for ESP8266 chips
// (c) 2022 Star Inc. (https://starinc.xyz)
// License: MIT

#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Initialize and start the SoftAP hotspot for phone pairing.
 * The AP SSID is generated as "caOS-Device_<MAC>" so each device is unique.
 *
 * @return ESP_OK on success
 */
esp_err_t wifi_ap_start(void);

/**
 * Get the AP SSID that was generated at startup (e.g. "caOS-Device_AABBCCDDEEFF").
 * Returns a pointer to an internal buffer — do not free.
 */
const char *wifi_ap_get_ssid(void);

#ifdef __cplusplus
}
#endif
