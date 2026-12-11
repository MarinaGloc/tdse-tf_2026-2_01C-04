#ifndef ALMACENAMIENTO_CONFIGURACION_H
#define ALMACENAMIENTO_CONFIGURACION_H

#include "configuracion.h"
#include <stddef.h>
#include <stdint.h>

#define TAMANIO_REGISTRO_CONFIGURACION 20u

bool almacenamiento_configuracion_codificar(const configuracion_t *configuracion, uint8_t *registro, size_t tamanio);
bool almacenamiento_configuracion_decodificar(const uint8_t *registro, size_t tamanio, configuracion_t *configuracion);

#endif
