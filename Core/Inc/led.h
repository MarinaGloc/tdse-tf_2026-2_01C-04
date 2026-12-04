#ifndef INC_LED_H_
#define INC_LED_H

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

void led_init(void);
void led_update(void);

uint32_t led_aciertos(void);
uint32_t led_errores(void);

#endif
