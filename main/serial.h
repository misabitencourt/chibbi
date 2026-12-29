#pragma once

#include <stdbool.h>
#include <stddef.h>

/* Must be called once, before any other serial function. */
void serial_init(void);

/* '\n' is sent as "\r\n". */
void serial_print(const char *text);

/* Blocks until a character is received. */
char serial_read_char(void);

/*
 * Reads until Enter into a null-terminated buffer, echoing the input ('*' if masked).
 * Returns false if the line did not fit in the buffer.
 */
bool serial_read_line(char *buffer, size_t size, bool masked);
