#ifndef SENSORES_H
#define SENSORES_H

#include <stdbool.h>
#include <stdint.h>

#define HUMEDAD_MAXIMA_SEGURA_PCT 60u

typedef struct { uint16_t seco; uint16_t humedo; } calibracion_sensor_t;
typedef struct { uint16_t nivel_crudo; uint16_t humedad_cruda; } lecturas_sensores_t;

uint8_t sensor_porcentaje(uint16_t valor_crudo, calibracion_sensor_t calibracion);
void sensores_establecer_crudos(lecturas_sensores_t *lecturas, uint16_t nivel_crudo, uint16_t humedad_cruda);
bool sensores_alimento_en_buen_estado(uint8_t humedad_pct);

#endif
