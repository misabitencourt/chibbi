idf_component_register(SRCS "main.c" "rendering.c" "repository.c" "serial.c" "http.c" "wifi.c"
                       PRIV_REQUIRES esp_driver_gpio esp_driver_spi esp_driver_uart esp_lcd nvs_flash
                                     esp_http_client mbedtls esp_wifi esp_netif esp_event
                       INCLUDE_DIRS "")
