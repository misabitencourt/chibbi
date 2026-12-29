#pragma once

#include <stddef.h>
#include <stdint.h>

#include "esp_err.h"
#include "nvs.h" /* ESP_ERR_NVS_NOT_FOUND */

/* Creates the entry, or overwrites it if the key already exists. length must be > 0. */
esp_err_t repository_save(unsigned int key, const uint8_t *data, size_t length);

/*
 * On input, *length is the capacity of buffer; on success, it is the stored size.
 * Pass buffer = NULL to only query the stored size.
 * Returns ESP_ERR_NVS_NOT_FOUND if the key does not exist.
 */
esp_err_t repository_load(unsigned int key, uint8_t *buffer, size_t *length);

/* Returns ESP_ERR_NVS_NOT_FOUND if the key does not exist. */
esp_err_t repository_delete(unsigned int key);
