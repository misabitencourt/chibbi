#include "chibbi.h"
#include "rendering.h"
#include "serial.h"
#include "wifi.h"

void app_main(void)
{
    static chibbi_display_t display;

    rendering_init(&display);
    rendering_draw_view(&display, "Hello, ESP32!");

    serial_init();
    wifi_configure();
    wifi_connect();
}
