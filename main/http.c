#include "http.h"

#include <stdbool.h>
#include <string.h>

#include "esp_crt_bundle.h"
#include "esp_http_client.h"

#define HTTP_DEFAULT_CONTENT_TYPE "application/json"
#define HTTP_TIMEOUT_MS 10000



// Example
// char body[512];
// http_response_t response = {.body = body, .body_size = sizeof(body)};

// esp_err_t err = http_post("http://192.168.0.10:3000/items",
//                           "{\"name\":\"chibbi\"}", NULL, &response);
// if (err == ESP_OK) {
//     printf("%d: %s\n", response.status_code, response.body);
// }

typedef struct {
    http_response_t *response;
    bool truncated;
} http_context_t;

static esp_err_t http_event_handler(esp_http_client_event_t *event)
{
    if (event->event_id != HTTP_EVENT_ON_DATA) {
        return ESP_OK;
    }

    http_context_t *context = event->user_data;
    http_response_t *response = context->response;
    const int status = esp_http_client_get_status_code(event->client);

    /* Bodies of redirect responses are not part of the final response. */
    if (response == NULL || response->body == NULL || response->body_size == 0 ||
        (status >= 300 && status < 400)) {
        return ESP_OK;
    }

    const size_t available = response->body_size - 1 - response->body_length;
    size_t length = event->data_len;
    if (length > available) {
        length = available;
        context->truncated = true;
    }

    memcpy(response->body + response->body_length, event->data, length);
    response->body_length += length;
    response->body[response->body_length] = '\0';
    return ESP_OK;
}

static esp_err_t http_request(esp_http_client_method_t method, const char *url,
                              const char *body, const char *content_type,
                              http_response_t *response)
{
    if (url == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    if (response != NULL) {
        response->status_code = 0;
        response->body_length = 0;
        if (response->body != NULL && response->body_size > 0) {
            response->body[0] = '\0';
        }
    }

    if (content_type == NULL) {
        content_type = HTTP_DEFAULT_CONTENT_TYPE;
    }

    http_context_t context = {.response = response};
    const esp_http_client_config_t config = {
        .url = url,
        .method = method,
        .timeout_ms = HTTP_TIMEOUT_MS,
        .event_handler = http_event_handler,
        .user_data = &context,
        .crt_bundle_attach = esp_crt_bundle_attach,
    };
    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL) {
        return ESP_FAIL;
    }

    esp_err_t err = esp_http_client_set_header(client, "Content-Type", content_type);
    if (err == ESP_OK) {
        err = esp_http_client_set_header(client, "Accept", content_type);
    }
    if (err == ESP_OK && body != NULL) {
        err = esp_http_client_set_post_field(client, body, strlen(body));
    }
    if (err == ESP_OK) {
        err = esp_http_client_perform(client);
    }

    if (err == ESP_OK) {
        if (response != NULL) {
            response->status_code = esp_http_client_get_status_code(client);
        }
        if (context.truncated) {
            err = ESP_ERR_INVALID_SIZE;
        }
    }

    esp_http_client_cleanup(client);
    return err;
}

esp_err_t http_get(const char *url, const char *content_type, http_response_t *response)
{
    return http_request(HTTP_METHOD_GET, url, NULL, content_type, response);
}

esp_err_t http_post(const char *url, const char *body, const char *content_type,
                    http_response_t *response)
{
    return http_request(HTTP_METHOD_POST, url, body, content_type, response);
}
