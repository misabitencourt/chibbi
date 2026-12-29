#pragma once

#include <stddef.h>

#include "esp_err.h"

/* The network must already be connected before calling these functions. */

typedef struct {
    char *body;         /* Caller's buffer, always null-terminated. NULL ignores the body. */
    size_t body_size;   /* Capacity of body, including the null terminator. */
    size_t body_length; /* Filled with the number of bytes stored in body. */
    int status_code;    /* Filled with the HTTP status, e.g. 200. */
} http_response_t;

/*
 * content_type = NULL means "application/json". response may be NULL.
 *
 * ESP_OK means a response was received, whatever its status code.
 * ESP_ERR_INVALID_SIZE means the body was truncated to fit the buffer.
 */
esp_err_t http_get(const char *url, const char *content_type, http_response_t *response);

/* body is a null-terminated string; NULL sends an empty body. */
esp_err_t http_post(const char *url, const char *body, const char *content_type,
                    http_response_t *response);
