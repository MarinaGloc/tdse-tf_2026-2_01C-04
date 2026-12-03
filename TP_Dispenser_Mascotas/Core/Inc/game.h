#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include <stdint.h>

#define GAME_CHANNEL_COUNT 4u
#define GAME_NO_BUTTON 0xFFu
typedef enum { GAME_NO_REWARD = 0, GAME_REWARD = 1 } game_result_t;
typedef struct { uint32_t response_timeout_ms; uint32_t blink_period_ms; } game_config_t;
typedef struct {
    game_config_t config;
    bool active;
    uint8_t target;
    uint32_t started_ms;
    uint32_t hits;
    uint32_t errors;
} game_t;

bool game_init(game_t *self, game_config_t config);
bool game_start(game_t *self, uint8_t target, uint32_t now_ms);
game_result_t game_update(game_t *self, uint8_t pressed_button, uint32_t now_ms);
bool game_active(const game_t *self);
uint8_t game_target(const game_t *self);
bool game_led_on(const game_t *self, uint32_t now_ms);
uint32_t game_hits(const game_t *self);
uint32_t game_errors(const game_t *self);

#endif
