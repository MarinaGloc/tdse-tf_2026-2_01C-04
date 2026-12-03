#include "game.h"

bool game_init(game_t *self, game_config_t config)
{
    if ((self == 0) || (config.response_timeout_ms == 0u) || (config.blink_period_ms == 0u)) return false;
    *self = (game_t){0};
    self->config = config;
    return true;
}

bool game_start(game_t *self, uint8_t target, uint32_t now_ms)
{
    if (self->active || (target >= GAME_CHANNEL_COUNT)) return false;
    self->active = true;
    self->target = target;
    self->started_ms = now_ms;
    return true;
}

game_result_t game_update(game_t *self, uint8_t pressed_button, uint32_t now_ms)
{
    if (!self->active) return GAME_NO_REWARD;
    if ((uint32_t)(now_ms - self->started_ms) >= self->config.response_timeout_ms) {
        self->active = false;
        self->errors++;
        return GAME_NO_REWARD;
    }
    if (pressed_button < GAME_CHANNEL_COUNT) {
        self->active = false;
        if (pressed_button == self->target) { self->hits++; return GAME_REWARD; }
        self->errors++;
        return GAME_NO_REWARD;
    }
    return GAME_NO_REWARD;
}

bool game_active(const game_t *self) { return self->active; }
uint8_t game_target(const game_t *self) { return self->target; }
bool game_led_on(const game_t *self, uint32_t now_ms) { return self->active && ((((uint32_t)(now_ms - self->started_ms) / self->config.blink_period_ms) & 1u) == 0u); }
uint32_t game_hits(const game_t *self) { return self->hits; }
uint32_t game_errors(const game_t *self) { return self->errors; }
