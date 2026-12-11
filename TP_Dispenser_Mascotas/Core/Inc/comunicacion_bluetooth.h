#ifndef COMUNICACION_BLUETOOTH_H
#define COMUNICACION_BLUETOOTH_H

#include "main.h"
#include <stdbool.h>
#include <stddef.h>

void comunicacion_bluetooth_inicializar(UART_HandleTypeDef *uart);
bool comunicacion_bluetooth_leer_linea(char *linea, size_t capacidad);
bool comunicacion_bluetooth_enviar_linea(const char *linea);

#endif
