idf_component_register(SRCS "main.c" "rendering.c" "repository.c" "serial.c"
                       PRIV_REQUIRES esp_driver_gpio esp_driver_spi esp_driver_uart esp_lcd nvs_flash
                       INCLUDE_DIRS "")
