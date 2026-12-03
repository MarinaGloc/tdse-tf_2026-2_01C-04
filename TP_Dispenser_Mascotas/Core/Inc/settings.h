#ifndef SETTINGS_H
#define SETTINGS_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t response_timeout_ms;
    uint8_t difficulty;
    uint16_t reward_limit;
} settings_t;

void settings_defaults(settings_t *settings);
bool settings_valid(const settings_t *settings);

#endif
