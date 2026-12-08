#ifndef APLICACION_H
#define APLICACION_H

#include "main.h"
#include <stdbool.h>

void aplicacion_inicializar(void);
void aplicacion_actualizar(uint32_t ahora_ms);
bool aplicacion_solicitar_programada(uint32_t ahora_ms);
uint32_t aplicacion_aciertos(void);
uint32_t aplicacion_errores(void);
uint32_t aplicacion_porciones(void);
uint32_t aplicacion_rechazadas(void);
uint16_t aplicacion_nivel_crudo(void);
uint16_t aplicacion_humedad_cruda(void);
uint8_t aplicacion_nivel_porcentaje(void);
uint8_t aplicacion_humedad_porcentaje(void);
bool aplicacion_alimento_en_buen_estado(void);

#endif
