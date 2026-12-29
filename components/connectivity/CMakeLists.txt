idf_component_register(SRCS "credentials.c" "portal.c" "network_config.c" "network_store.c" "lan.c" "time_sync.c" "status.c" "test_session.c" "ota_session.c" "ota_transfer.c"
                       INCLUDE_DIRS "include"
                       REQUIRES settings sensors clock_core clock_io
                       PRIV_REQUIRES nvs_flash nvs_sec_provider efuse esp_wifi
                                     esp_netif esp_event esp_http_server esp_timer
                                     esp_security freertos lwip log esp_app_format esp_system app_update bootloader_support mbedtls)
