#ifndef BUTTON_FILTER_H
#define BUTTON_FILTER_H

#include <stdbool.h>
#include <stdint.h>

typedef struct { bool raw; bool stable; uint32_t changed_ms; } button_filter_t;
void button_filter_init(button_filter_t *self, bool pressed, uint32_t now_ms);
bool button_filter_update(button_filter_t *self, bool pressed, uint32_t now_ms);

#endif
