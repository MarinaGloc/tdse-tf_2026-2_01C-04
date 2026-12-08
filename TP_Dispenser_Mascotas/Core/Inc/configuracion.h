#ifndef CONFIGURACION_H
#define CONFIGURACION_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t tiempo_respuesta_ms;
    uint8_t dificultad;
    uint16_t limite_premios;
} configuracion_t;

void configuracion_predeterminada(configuracion_t *configuracion);
bool configuracion_valida(const configuracion_t *configuracion);

#endif
