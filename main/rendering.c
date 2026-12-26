#include "rendering.h"

#include <stdint.h>

#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_lcd_ili9341.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lvgl_port.h"

void rendering_init(chibbi_display_t *display)
{
    const gpio_config_t backlight = {
        .pin_bit_mask = 1ULL << LCD_BACKLIGHT,
        .mode = GPIO_MODE_OUTPUT,
    };
    ESP_ERROR_CHECK(gpio_config(&backlight));
    ESP_ERROR_CHECK(gpio_set_level(LCD_BACKLIGHT, 0));

    const spi_bus_config_t bus = {
        .mosi_io_num = LCD_MOSI,
        .miso_io_num = -1,
        .sclk_io_num = LCD_CLOCK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = LCD_WIDTH * LCD_DRAW_LINES * sizeof(uint16_t),
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_HOST, &bus, SPI_DMA_CH_AUTO));

    esp_lcd_panel_io_handle_t io = NULL;
    const esp_lcd_panel_io_spi_config_t io_config = {
        .cs_gpio_num = LCD_CS,
        .dc_gpio_num = LCD_DC,
        .spi_mode = 0,
        .pclk_hz = 20 * 1000 * 1000,
        .trans_queue_depth = 10,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi(LCD_HOST, &io_config, &io));

    const esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = -1,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
    };
    ESP_ERROR_CHECK(esp_lcd_new_panel_ili9341(io, &panel_config, &display->panel));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(display->panel));
    ESP_ERROR_CHECK(esp_lcd_panel_init(display->panel));
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(display->panel, true));

    const lvgl_port_cfg_t lvgl_config = ESP_LVGL_PORT_INIT_CONFIG();
    ESP_ERROR_CHECK(lvgl_port_init(&lvgl_config));

    const lvgl_port_display_cfg_t display_config = {
        .io_handle = io,
        .panel_handle = display->panel,
        .buffer_size = LCD_WIDTH * LCD_DRAW_LINES,
        .double_buffer = false,
        .hres = LCD_WIDTH,
        .vres = LCD_HEIGHT,
        .color_format = LV_COLOR_FORMAT_RGB565,
        .rotation = {
            .mirror_x = true,
        },
        .flags = {
            .buff_dma = true,
            .swap_bytes = true,
        },
    };
    display->lvgl_display = lvgl_port_add_disp(&display_config);
    ESP_ERROR_CHECK(display->lvgl_display != NULL ? ESP_OK : ESP_FAIL);
}

void rendering_draw_view(chibbi_display_t *display, const char *text)
{
    ESP_ERROR_CHECK(text != NULL ? ESP_OK : ESP_ERR_INVALID_ARG);
    ESP_ERROR_CHECK(lvgl_port_lock(0) ? ESP_OK : ESP_FAIL);

    lv_obj_t *screen = lv_display_get_screen_active(display->lvgl_display);
    lv_obj_clean(screen);
    lv_obj_set_style_bg_color(screen, lv_color_hex(0x0000ff), 0);

    lv_obj_t *circle = lv_obj_create(screen);
    ESP_ERROR_CHECK(circle != NULL ? ESP_OK : ESP_ERR_NO_MEM);
    lv_obj_remove_style_all(circle);
    lv_obj_set_pos(circle, 75, 75);
    lv_obj_set_size(circle, 90, 90);
    lv_obj_set_style_radius(circle, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(circle, lv_color_hex(0xffff00), 0);
    lv_obj_set_style_bg_opa(circle, LV_OPA_COVER, 0);

    lv_obj_t *rectangle = lv_obj_create(screen);
    ESP_ERROR_CHECK(rectangle != NULL ? ESP_OK : ESP_ERR_NO_MEM);
    lv_obj_remove_style_all(rectangle);
    lv_obj_set_pos(rectangle, 40, 210);
    lv_obj_set_size(rectangle, 160, 50);
    lv_obj_set_style_bg_color(rectangle, lv_color_hex(0xff0000), 0);
    lv_obj_set_style_bg_opa(rectangle, LV_OPA_COVER, 0);

    lv_obj_t *label = lv_label_create(screen);
    ESP_ERROR_CHECK(label != NULL ? ESP_OK : ESP_ERR_NO_MEM);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_color(label, lv_color_hex(0xffffff), 0);
    lv_obj_align(label, LV_ALIGN_TOP_MID, 0, 178);

    lvgl_port_unlock();
    ESP_ERROR_CHECK(gpio_set_level(LCD_BACKLIGHT, 1));
}
