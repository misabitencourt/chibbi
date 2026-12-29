#include <string.h>

#include "chibbi.h"
#include "rendering.h"
#include "repository.h"
#include "serial.h"

static bool is_stored(unsigned int key)
{
    size_t length = 0;
    const esp_err_t err = repository_load(key, NULL, &length);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        return false;
    }
    ESP_ERROR_CHECK(err);
    return true;
}

static void prompt(const char *label, char *buffer, size_t size, size_t min_length, bool masked)
{
    while (true) {
        serial_print(label);
        const bool fits = serial_read_line(buffer, size, masked);
        if (fits && strlen(buffer) >= min_length) {
            return;
        }
        serial_print("Invalid length, try again.\n");
    }
}

static void configure_wifi(void)
{
    if (is_stored(REPOSITORY_KEY_WIFI_SSID) && is_stored(REPOSITORY_KEY_WIFI_PASSWORD)) {
        return;
    }

    char ssid[WIFI_SSID_MAX_LENGTH + 1];
    char password[WIFI_PASSWORD_MAX_LENGTH + 1];

    serial_print("\nWi-Fi is not configured.\n");
    prompt("Network name: ", ssid, sizeof(ssid), 1, false);
    prompt("Password (empty for open network): ", password, sizeof(password), 0, true);

    /* The null terminator is stored too, so an empty password is still a valid entry. */
    ESP_ERROR_CHECK(repository_save(REPOSITORY_KEY_WIFI_SSID,
                                    (const uint8_t *)ssid, strlen(ssid) + 1));
    ESP_ERROR_CHECK(repository_save(REPOSITORY_KEY_WIFI_PASSWORD,
                                    (const uint8_t *)password, strlen(password) + 1));
    serial_print("Wi-Fi settings saved.\n");
}

void app_main(void)
{
    static chibbi_display_t display;

    rendering_init(&display);
    rendering_draw_view(&display, "Hello, ESP32!");

    serial_init();
    configure_wifi();
}
