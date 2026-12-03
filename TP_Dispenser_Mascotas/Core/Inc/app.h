#ifndef APP_H
#define APP_H

#include "main.h"
#include <stdbool.h>

void app_init(void);
void app_update(uint32_t now_ms);
bool app_request_scheduled(uint32_t now_ms);
uint32_t app_hits(void);
uint32_t app_errors(void);
uint32_t app_portions(void);
uint32_t app_rejected(void);
uint16_t app_level_raw(void);
uint16_t app_humidity_raw(void);
uint8_t app_level_percent(void);
uint8_t app_humidity_percent(void);

#endif
