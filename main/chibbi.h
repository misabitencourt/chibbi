#pragma once

#include "driver/spi_master.h"
#include "esp_lcd_types.h"
#include "lvgl.h"

#define LCD_WIDTH 240
#define LCD_HEIGHT 320
#define LCD_DRAW_LINES 20
#define LCD_HOST SPI2_HOST

#define LCD_MOSI 13
#define LCD_CLOCK 14
#define LCD_CS 15
#define LCD_DC 2
#define LCD_BACKLIGHT 21

typedef struct {
    esp_lcd_panel_handle_t panel;
    lv_display_t *lvgl_display;
} chibbi_display_t;
