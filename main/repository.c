#include "repository.h"

#include <stdio.h>

#include "nvs.h"
#include "nvs_flash.h"

#define REPOSITORY_NAMESPACE "repository"

static esp_err_t repository_open(unsigned int key, char *nvs_key, nvs_handle_t *handle)
{
    /* Does nothing if NVS is already initialized. */
    esp_err_t err = nvs_flash_init();
    if (err != ESP_OK) {
        return err;
    }

    /* NVS keys are strings of up to 15 characters. */
    snprintf(nvs_key, NVS_KEY_NAME_MAX_SIZE, "%u", key);

    return nvs_open(REPOSITORY_NAMESPACE, NVS_READWRITE, handle);
}

esp_err_t repository_save(unsigned int key, const uint8_t *data, size_t length)
{
    if (data == NULL || length == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    char nvs_key[NVS_KEY_NAME_MAX_SIZE];
    nvs_handle_t handle;
    esp_err_t err = repository_open(key, nvs_key, &handle);
    if (err != ESP_OK) {
        return err;
    }

    err = nvs_set_blob(handle, nvs_key, data, length);
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }

    nvs_close(handle);
    return err;
}

esp_err_t repository_load(unsigned int key, uint8_t *buffer, size_t *length)
{
    if (length == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    char nvs_key[NVS_KEY_NAME_MAX_SIZE];
    nvs_handle_t handle;
    esp_err_t err = repository_open(key, nvs_key, &handle);
    if (err != ESP_OK) {
        return err;
    }

    err = nvs_get_blob(handle, nvs_key, buffer, length);

    nvs_close(handle);
    return err;
}

esp_err_t repository_delete(unsigned int key)
{
    char nvs_key[NVS_KEY_NAME_MAX_SIZE];
    nvs_handle_t handle;
    esp_err_t err = repository_open(key, nvs_key, &handle);
    if (err != ESP_OK) {
        return err;
    }

    err = nvs_erase_key(handle, nvs_key);
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }

    nvs_close(handle);
    return err;
}
