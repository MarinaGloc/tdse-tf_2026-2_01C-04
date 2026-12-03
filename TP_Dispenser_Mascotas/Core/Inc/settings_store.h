#ifndef SETTINGS_STORE_H
#define SETTINGS_STORE_H

#include "settings.h"
#include <stddef.h>
#include <stdint.h>

#define SETTINGS_RECORD_SIZE 20u

bool settings_store_encode(const settings_t *settings, uint8_t *record, size_t size);
bool settings_store_decode(const uint8_t *record, size_t size, settings_t *settings);

#endif
