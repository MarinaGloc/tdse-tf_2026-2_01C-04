#ifndef INC_SERVO_H_
#define INC_SERVO_H_

#include "main.h"
#include <stdint.h>
#include <stdbool.h>

void servo_init(TIM_HandleTypeDef *htim, uint32_t canal);
void servo_update(void);

bool servo_dispensar(void);

#endif
