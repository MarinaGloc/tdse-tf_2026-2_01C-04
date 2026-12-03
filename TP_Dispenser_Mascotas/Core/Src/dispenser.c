#include "dispenser.h"

static bool elapsed(uint32_t now, uint32_t since, uint32_t duration)
{
    return (uint32_t)(now - since) >= duration;
}

bool dispenser_init(dispenser_t *self, dispenser_config_t config, uint32_t now_ms)
{
    if ((self == 0) || (config.max_portions == 0u) || (config.window_ms == 0u) || (config.dispense_ms == 0u)) return false;
    *self = (dispenser_t){0};
    self->config = config;
    self->state = DISPENSER_AVAILABLE;
    self->window_started_ms = now_ms;
    return true;
}

void dispenser_update(dispenser_t *self, uint32_t now_ms)
{
    if (elapsed(now_ms, self->window_started_ms, self->config.window_ms)) {
        self->window_started_ms = now_ms;
        self->portions_in_window = 0u;
        if (self->state == DISPENSER_BLOCKED) self->state = DISPENSER_AVAILABLE;
    }
    if ((self->state == DISPENSER_DISPENSING) && elapsed(now_ms, self->dispensing_started_ms, self->config.dispense_ms)) {
        self->state = (self->portions_in_window >= self->config.max_portions) ? DISPENSER_BLOCKED : DISPENSER_AVAILABLE;
    }
}

bool dispenser_request(dispenser_t *self, uint32_t now_ms)
{
    dispenser_update(self, now_ms);
    if (self->state != DISPENSER_AVAILABLE) {
        self->rejected++;
        return false;
    }
    if (self->portions_in_window >= self->config.max_portions) {
        self->rejected++;
        self->state = DISPENSER_BLOCKED;
        return false;
    }
    self->portions_in_window++;
    self->delivered++;
    self->dispensing_started_ms = now_ms;
    self->state = DISPENSER_DISPENSING;
    return true;
}

dispenser_state_t dispenser_state(const dispenser_t *self) { return self->state; }
uint32_t dispenser_delivered(const dispenser_t *self) { return self->delivered; }
uint32_t dispenser_rejected(const dispenser_t *self) { return self->rejected; }
