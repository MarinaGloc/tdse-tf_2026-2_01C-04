#ifndef FILTRO_BOTON_H
#define FILTRO_BOTON_H

#include <stdbool.h>
#include <stdint.h>

typedef struct { bool crudo; bool estable; uint32_t cambio_ms; } filtro_boton_t;
void filtro_boton_inicializar(filtro_boton_t *filtro, bool presionado, uint32_t ahora_ms);
bool filtro_boton_actualizar(filtro_boton_t *filtro, bool presionado, uint32_t ahora_ms);

#endif
