#ifndef PROTOCOLO_H
#define PROTOCOLO_H

#include "configuracion.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { uint32_t aciertos, errores, porciones, rechazadas; } estadisticas_protocolo_t;
typedef struct { uint8_t nivel_pct, humedad_pct; bool buen_estado; } sensores_protocolo_t;
typedef bool (*funcion_guardar_configuracion_t)(const configuracion_t *configuracion, void *contexto);

size_t protocolo_ejecutar(const char *comando, configuracion_t *configuracion,
                          estadisticas_protocolo_t estadisticas, sensores_protocolo_t sensores,
                          funcion_guardar_configuracion_t guardar, void *contexto,
                          char *respuesta, size_t capacidad);

#endif
