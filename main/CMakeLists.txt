idf_component_register(SRCS "main.c" "rendering.c" "repository.c" "serial.c" "http.c"
                       PRIV_REQUIRES esp_driver_gpio esp_driver_spi esp_driver_uart esp_lcd nvs_flash
                                     esp_http_client mbedtls
                       INCLUDE_DIRS "")
