idf_component_register(SRCS "init_main.c"
                            "wifi_ap.c"
                            "wifi_sta.c"
                            "setup_server.c"
                            "caos_client.c"
                       INCLUDE_DIRS "."
                       REQUIRES esp_wifi esp_event esp_netif nvs_flash esp_http_server esp_http_client json driver)
