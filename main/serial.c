#include "serial.h"

#include <stdint.h>

#include "driver/uart.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "sdkconfig.h"

#define SERIAL_PORT CONFIG_ESP_CONSOLE_UART_NUM
#define SERIAL_RX_BUFFER_SIZE 256

void serial_init(void)
{
    const uart_config_t config = {
        .baud_rate = CONFIG_ESP_CONSOLE_UART_BAUDRATE,
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    ESP_ERROR_CHECK(uart_driver_install(SERIAL_PORT, SERIAL_RX_BUFFER_SIZE, 0, 0, NULL, 0));
    ESP_ERROR_CHECK(uart_param_config(SERIAL_PORT, &config));
}

void serial_print(const char *text)
{
    for (; *text != '\0'; text++) {
        if (*text == '\n') {
            uart_write_bytes(SERIAL_PORT, "\r", 1);
        }
        uart_write_bytes(SERIAL_PORT, text, 1);
    }
}

char serial_read_char(void)
{
    char c;
    while (uart_read_bytes(SERIAL_PORT, &c, 1, portMAX_DELAY) != 1) {
    }
    return c;
}

bool serial_read_line(char *buffer, size_t size, bool masked)
{
    /* Terminals may send "\r\n" for Enter; the '\n' must not end the next line. */
    static bool previous_was_cr = false;
    size_t length = 0;
    size_t overflow = 0;

    while (true) {
        const char c = serial_read_char();
        const bool skip = previous_was_cr && c == '\n';
        previous_was_cr = c == '\r';

        if (skip) {
            continue;
        }
        if (c == '\r' || c == '\n') {
            break;
        }

        if (c == '\b' || c == 0x7f) {
            if (overflow > 0) {
                overflow--;
            } else if (length > 0) {
                length--;
            } else {
                continue;
            }
            serial_print("\b \b");
        } else if ((uint8_t)c >= ' ') {
            if (length + 1 < size) {
                buffer[length++] = c;
            } else {
                overflow++;
            }
            const char echo[] = {masked ? '*' : c, '\0'};
            serial_print(echo);
        }
    }

    buffer[length] = '\0';
    serial_print("\n");
    return overflow == 0;
}
