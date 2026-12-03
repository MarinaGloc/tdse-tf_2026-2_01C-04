#ifndef BLUETOOTH_UART_H
#define BLUETOOTH_UART_H
#include "main.h"
#include <stdbool.h>
#include <stddef.h>
void bluetooth_uart_init(UART_HandleTypeDef *uart);
bool bluetooth_uart_poll_line(char *line, size_t capacity);
bool bluetooth_uart_send_line(const char *line);
#endif
