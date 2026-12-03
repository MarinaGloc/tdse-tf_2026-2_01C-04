#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "settings.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct { uint32_t hits, errors, portions, rejected; } protocol_stats_t;
typedef bool (*protocol_save_fn)(const settings_t *settings, void *context);
size_t protocol_execute(const char *command, settings_t *settings, protocol_stats_t stats,
                        protocol_save_fn save, void *context, char *response, size_t capacity);

#endif
