#ifndef CONFIGURACION_FLASH_H
#define CONFIGURACION_FLASH_H

#include "configuracion.h"
#include <stdbool.h>

bool configuracion_flash_cargar(configuracion_t *configuracion);
bool configuracion_flash_guardar(const configuracion_t *configuracion);

#endif
