#ifndef INC_SENSORES_H_
#define INC_SENSORES_H_

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

void sensores_init(ADC_HandleTypeDef *hadc);
void sensores_update(void);

uint8_t sensores_nivel_comida(void);
uint8_t sensores_humedad(void);
bool sensores_alimento_en_buen_estado(void);

#endif
