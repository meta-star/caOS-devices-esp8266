// caOS-devices-esp8266 - caOS Device System for ESP8266 chips
// (c) 2022 Star Inc. (https://starinc.xyz)
// License: MIT

#pragma once

#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CAOS_CLIENT_STATE_ONLINE          0
#define CAOS_CLIENT_STATE_OFFLINE         1
#define CAOS_CLIENT_STATE_UNAUTHORIZED    2
#define CAOS_CLIENT_STATE_NETWORK_ERROR   3
#define CAOS_CLIENT_STATE_UNKNOWN_ERROR   4

typedef struct caos_client_device_profile {
    char *device_name;
} caos_client_device_profile_t;

/**
 * Check the current connection state to the caOS cloud.
 * Returns CAOS_CLIENT_STATE_ONLINE if Wi-Fi STA is up, NETWORK_ERROR otherwise.
 */
int caos_client_get_state(void);

/**
 * Fetch the device profile from the caOS cloud API.
 * Caller must free() the returned profile.
 */
caos_client_device_profile_t *caos_client_get_device_profile(void);

/**
 * Start the background polling task that periodically queries the cloud API
 * and drives the relay GPIO based on the response (ON/OFF).
 */
esp_err_t caos_client_start_polling(void);

#ifdef __cplusplus
}
#endif
