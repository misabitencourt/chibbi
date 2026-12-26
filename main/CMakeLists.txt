idf_component_register(SRCS "main.c" "rendering.c"
                       PRIV_REQUIRES esp_driver_gpio esp_driver_spi esp_lcd
                       INCLUDE_DIRS "")
