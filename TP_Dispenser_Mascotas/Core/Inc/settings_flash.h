#ifndef SETTINGS_FLASH_H
#define SETTINGS_FLASH_H
#include "settings.h"
#include <stdbool.h>
bool settings_flash_load(settings_t *settings);
bool settings_flash_save(const settings_t *settings);
#endif
