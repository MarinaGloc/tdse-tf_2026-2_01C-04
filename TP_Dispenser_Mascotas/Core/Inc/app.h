#ifndef APP_H
#define APP_H

#include "main.h"
#include <stdbool.h>

void app_inicializar(void);
void app_actualizar(uint32_t ahora_ms);
bool app_solicitar_programada(uint32_t ahora_ms);
uint32_t app_aciertos(void);
uint32_t app_errores(void);
uint32_t app_porciones(void);
uint32_t app_rechazadas(void);
uint16_t app_nivel_crudo(void);
uint16_t app_humedad_cruda(void);
uint8_t app_nivel_porcentaje(void);
uint8_t app_humedad_porcentaje(void);
bool app_alimento_en_buen_estado(void);

#endif
