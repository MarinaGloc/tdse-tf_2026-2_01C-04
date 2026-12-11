/* comunicacion_bluetooth.c
- Capa de recepcion y envio de lineas de texto por UART hacia el modulo Bluetooth.
- Acumula bytes sin bloquear hasta detectar fin de linea (\r o \n) y descarta tramas demasiado largas.
(Esto aun no fue testeado)
*/

#include "comunicacion_bluetooth.h"

#include <string.h>

#define LINEA_MAXIMA 79u

static UART_HandleTypeDef *puerto;
static char bufer[LINEA_MAXIMA + 1u];
static size_t longitud;
static bool descartando;

void comunicacion_bluetooth_inicializar(UART_HandleTypeDef *uart)
{
    puerto = uart;
    longitud = 0u;
    descartando = false;
}

bool comunicacion_bluetooth_leer_linea(char *linea, size_t capacidad)
{
    uint8_t byte;
    if ((puerto == 0) || (linea == 0) || (capacidad == 0u)) return false;
    while (HAL_UART_Receive(puerto, &byte, 1u, 0u) == HAL_OK) {
        if ((byte == '\r') || (byte == '\n')) {
            if (descartando) {
                descartando = false;
                longitud = 0u;
                strncpy(linea, "?", capacidad);
                linea[capacidad - 1u] = '\0';
                return true;
            }
            if (longitud == 0u) continue;
            bufer[longitud] = '\0';
            strncpy(linea, bufer, capacidad);
            linea[capacidad - 1u] = '\0';
            longitud = 0u;
            return true;
        }
        if (descartando) continue;
        if (longitud < LINEA_MAXIMA) bufer[longitud++] = (char)byte;
        else descartando = true;
    }
    return false;
}

bool comunicacion_bluetooth_enviar_linea(const char *linea)
{
    static const uint8_t salto[2] = {'\r', '\n'};
    size_t cantidad;
    if ((puerto == 0) || (linea == 0)) return false;
    cantidad = strlen(linea);
    return (HAL_UART_Transmit(puerto, (const uint8_t *)linea, (uint16_t)cantidad, 100u) == HAL_OK) &&
           (HAL_UART_Transmit(puerto, salto, 2u, 100u) == HAL_OK);
}
