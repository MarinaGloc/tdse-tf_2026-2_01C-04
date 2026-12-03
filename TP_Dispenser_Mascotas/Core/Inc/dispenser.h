#ifndef DISPENSER_H
#define DISPENSER_H

#include <stdbool.h>
#include <stdint.h>

typedef enum { DISPENSER_AVAILABLE, DISPENSER_DISPENSING, DISPENSER_BLOCKED } dispenser_state_t;
typedef struct { uint16_t max_portions; uint32_t window_ms; uint32_t dispense_ms; } dispenser_config_t;
typedef struct {
    dispenser_config_t config;
    dispenser_state_t state;
    uint32_t window_started_ms;
    uint32_t dispensing_started_ms;
    uint16_t portions_in_window;
    uint32_t delivered;
    uint32_t rejected;
} dispenser_t;

bool dispenser_init(dispenser_t *self, dispenser_config_t config, uint32_t now_ms);
bool dispenser_request(dispenser_t *self, uint32_t now_ms);
void dispenser_update(dispenser_t *self, uint32_t now_ms);
dispenser_state_t dispenser_state(const dispenser_t *self);
uint32_t dispenser_delivered(const dispenser_t *self);
uint32_t dispenser_rejected(const dispenser_t *self);

#endif
