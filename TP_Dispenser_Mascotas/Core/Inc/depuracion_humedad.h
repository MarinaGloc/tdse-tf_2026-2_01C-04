#ifndef DEPURACION_HUMEDAD_H
#define DEPURACION_HUMEDAD_H

#include <stdbool.h>
#include <stdint.h>

void depuracion_humedad_solicitar(uint8_t humedad_pct, bool estado_bueno);
void depuracion_humedad_actualizar(void);

#endif
