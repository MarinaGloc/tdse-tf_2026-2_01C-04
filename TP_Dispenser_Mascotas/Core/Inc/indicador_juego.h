#ifndef INDICADOR_JUEGO_H
#define INDICADOR_JUEGO_H

#include "juego.h"

#include <stdint.h>

#define INDICADOR_PULSADO_MS 300u

typedef struct {
    uint32_t inicio_ms;
    uint32_t duracion_resultado_ms;
    uint8_t canal_pulsado;
    uint8_t canal_resultado;
    uint16_t duracion_pulsado_ms;
} indicador_juego_t;

void indicador_juego_iniciar(indicador_juego_t *indicador, uint8_t canal_pulsado,
                             uint8_t canal_resultado, uint32_t duracion_resultado_ms,
                             uint32_t ahora_ms);
uint8_t indicador_juego_canal(const indicador_juego_t *indicador, uint32_t ahora_ms);

#endif
