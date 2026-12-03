#include "button_filter.h"

#define DEBOUNCE_MS 20u

void button_filter_init(button_filter_t *self, bool pressed, uint32_t now_ms)
{
    self->raw = pressed;
    self->stable = pressed;
    self->changed_ms = now_ms;
}

bool button_filter_update(button_filter_t *self, bool pressed, uint32_t now_ms)
{
    if (pressed != self->raw) { self->raw = pressed; self->changed_ms = now_ms; }
    if ((pressed != self->stable) && ((uint32_t)(now_ms - self->changed_ms) >= DEBOUNCE_MS)) {
        self->stable = pressed;
        return pressed;
    }
    return false;
}
