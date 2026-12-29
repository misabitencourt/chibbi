#include "wifi.h"

#include <stdio.h>
#include <string.h>

#include "esp_event.h"
#include "esp_netif.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"

#include "chibbi.h"
#include "repository.h"
#include "serial.h"

#define WIFI_PASSWORD_MIN_LENGTH 8
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_RETRY_DELAY_MS 2000

static EventGroupHandle_t wifi_events;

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

void wifi_configure(void)
{
    if (is_stored(REPOSITORY_KEY_WIFI_SSID) && is_stored(REPOSITORY_KEY_WIFI_PASSWORD)) {
        return;
    }

    char ssid[WIFI_SSID_MAX_LENGTH + 1];
    char password[WIFI_PASSWORD_MAX_LENGTH + 1];

    serial_print("\nWi-Fi is not configured.\n");
    prompt("Network name: ", ssid, sizeof(ssid), 1, false);
    while (true) {
        prompt("Password (empty for open network): ", password, sizeof(password), 0, true);
        if (password[0] == '\0' || strlen(password) >= WIFI_PASSWORD_MIN_LENGTH) {
            break;
        }
        serial_print("The password needs at least 8 characters.\n");
    }

    /* The null terminator is stored too, so an empty password is still a valid entry. */
    ESP_ERROR_CHECK(repository_save(REPOSITORY_KEY_WIFI_SSID,
                                    (const uint8_t *)ssid, strlen(ssid) + 1));
    ESP_ERROR_CHECK(repository_save(REPOSITORY_KEY_WIFI_PASSWORD,
                                    (const uint8_t *)password, strlen(password) + 1));
    serial_print("Wi-Fi settings saved.\n");
}

static void wifi_event_handler(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    char message[64];

    if (base == WIFI_EVENT && id == WIFI_EVENT_STA_START) {
        ESP_ERROR_CHECK(esp_wifi_connect());
    } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
        const wifi_event_sta_disconnected_t *event = data;
        xEventGroupClearBits(wifi_events, WIFI_CONNECTED_BIT);
        snprintf(message, sizeof(message), "Wi-Fi disconnected (reason %d), retrying...\n",
                 event->reason);
        serial_print(message);
        vTaskDelay(pdMS_TO_TICKS(WIFI_RETRY_DELAY_MS));
        ESP_ERROR_CHECK(esp_wifi_connect());
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        const ip_event_got_ip_t *event = data;
        snprintf(message, sizeof(message), "Wi-Fi connected, IP: " IPSTR "\n",
                 IP2STR(&event->ip_info.ip));
        serial_print(message);
        xEventGroupSetBits(wifi_events, WIFI_CONNECTED_BIT);
    }
}

void wifi_connect(void)
{
    char ssid[WIFI_SSID_MAX_LENGTH + 1];
    char password[WIFI_PASSWORD_MAX_LENGTH + 1];
    size_t ssid_size = sizeof(ssid);
    size_t password_size = sizeof(password);
    ESP_ERROR_CHECK(repository_load(REPOSITORY_KEY_WIFI_SSID, (uint8_t *)ssid, &ssid_size));
    ESP_ERROR_CHECK(repository_load(REPOSITORY_KEY_WIFI_PASSWORD,
                                    (uint8_t *)password, &password_size));

    wifi_events = xEventGroupCreate();
    ESP_ERROR_CHECK(wifi_events != NULL ? ESP_OK : ESP_ERR_NO_MEM);

    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    ESP_ERROR_CHECK(esp_netif_create_default_wifi_sta() != NULL ? ESP_OK : ESP_FAIL);

    const wifi_init_config_t init_config = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&init_config));
    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID,
                                               wifi_event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP,
                                               wifi_event_handler, NULL));

    /* The credentials are already in the repository, so the driver need not store them. */
    ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));

    /* The driver's fields are not null-terminated when completely filled. */
    wifi_config_t config = {0};
    memcpy(config.sta.ssid, ssid, strnlen(ssid, sizeof(config.sta.ssid)));
    memcpy(config.sta.password, password, strnlen(password, sizeof(config.sta.password)));

    const esp_err_t err = esp_wifi_set_config(WIFI_IF_STA, &config);
    if (err != ESP_OK) {
        serial_print("The saved Wi-Fi settings are invalid.\n");
        return;
    }

    serial_print("Connecting to Wi-Fi...\n");
    ESP_ERROR_CHECK(esp_wifi_start());
    xEventGroupWaitBits(wifi_events, WIFI_CONNECTED_BIT, pdFALSE, pdTRUE, portMAX_DELAY);
}
