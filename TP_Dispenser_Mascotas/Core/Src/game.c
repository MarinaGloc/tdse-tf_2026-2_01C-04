#include "game.h"

#include <string.h>

#define GAME_STEP_MS (GAME_LED_ON_MS + GAME_LED_GAP_MS)

static void advance_presentation(game_t *self, uint32_t now_ms)
{
    uint32_t duration_ms;
    if ((self == 0) || (self->state != GAME_PRESENTING)) return;
    duration_ms = (uint32_t)self->sequence_length * GAME_STEP_MS;
    if ((uint32_t)(now_ms - self->state_started_ms) >= duration_ms) {
        self->state = GAME_WAITING_INPUT;
        self->response_started_ms = self->state_started_ms + duration_ms;
    }
}

bool game_init(game_t *self, game_config_t config)
{
    if ((self == 0) || (config.response_timeout_ms == 0u)) return false;
    *self = (game_t){0};
    self->config = config;
    return true;
}

bool game_start_sequence(game_t *self, const uint8_t *sequence, uint8_t length, uint32_t now_ms)
{
    uint8_t i;
    if ((self == 0) || (sequence == 0) || (self->state != GAME_IDLE) ||
        (length == 0u) || (length > GAME_MAX_SEQUENCE)) return false;
    for (i = 0u; i < length; i++) if (sequence[i] >= GAME_CHANNEL_COUNT) return false;
    memcpy(self->sequence, sequence, length);
    self->sequence_length = length;
    self->input_index = 0u;
    self->state_started_ms = now_ms;
    self->state = GAME_PRESENTING;
    return true;
}

game_result_t game_update(game_t *self, uint8_t pressed_button, uint32_t now_ms)
{
    if (self == 0) return GAME_NO_REWARD;
    advance_presentation(self, now_ms);
    if (self->state != GAME_WAITING_INPUT) return GAME_NO_REWARD;
    if ((uint32_t)(now_ms - self->response_started_ms) >= self->config.response_timeout_ms) {
        self->state = GAME_IDLE;
        self->errors++;
        return GAME_NO_REWARD;
    }
    if (pressed_button < GAME_CHANNEL_COUNT) {
        if (pressed_button != self->sequence[self->input_index]) {
            self->state = GAME_IDLE;
            self->errors++;
            return GAME_NO_REWARD;
        }
        self->input_index++;
        if (self->input_index == self->sequence_length) {
            self->state = GAME_IDLE;
            self->hits++;
            return GAME_REWARD;
        }
        self->response_started_ms = now_ms;
    }
    return GAME_NO_REWARD;
}

uint8_t game_presented_channel(const game_t *self, uint32_t now_ms)
{
    uint32_t elapsed_ms;
    uint32_t slot;
    if ((self == 0) || (self->state != GAME_PRESENTING)) return GAME_NO_BUTTON;
    elapsed_ms = (uint32_t)(now_ms - self->state_started_ms);
    slot = elapsed_ms / GAME_STEP_MS;
    if ((slot >= self->sequence_length) || ((elapsed_ms % GAME_STEP_MS) >= GAME_LED_ON_MS)) return GAME_NO_BUTTON;
    return self->sequence[slot];
}

void game_set_timeout(game_t *self, uint32_t timeout_ms)
{
    if ((self != 0) && (timeout_ms > 0u)) self->config.response_timeout_ms = timeout_ms;
}

bool game_active(const game_t *self) { return (self != 0) && (self->state != GAME_IDLE); }
uint32_t game_hits(const game_t *self) { return self == 0 ? 0u : self->hits; }
uint32_t game_errors(const game_t *self) { return self == 0 ? 0u : self->errors; }
