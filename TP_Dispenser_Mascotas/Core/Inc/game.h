#ifndef GAME_H
#define GAME_H

#include <stdbool.h>
#include <stdint.h>

#define GAME_CHANNEL_COUNT 4u
#define GAME_MAX_SEQUENCE 3u
#define GAME_LED_ON_MS 500u
#define GAME_LED_GAP_MS 250u
#define GAME_NO_BUTTON 0xFFu
typedef enum { GAME_NO_REWARD = 0, GAME_REWARD = 1 } game_result_t;
typedef enum { GAME_IDLE = 0, GAME_PRESENTING, GAME_WAITING_INPUT } game_state_t;
typedef struct { uint32_t response_timeout_ms; } game_config_t;
typedef struct {
    game_config_t config;
    game_state_t state;
    uint8_t sequence[GAME_MAX_SEQUENCE];
    uint8_t sequence_length;
    uint8_t input_index;
    uint32_t state_started_ms;
    uint32_t response_started_ms;
    uint32_t hits;
    uint32_t errors;
} game_t;

bool game_init(game_t *self, game_config_t config);
bool game_start_sequence(game_t *self, const uint8_t *sequence, uint8_t length, uint32_t now_ms);
game_result_t game_update(game_t *self, uint8_t pressed_button, uint32_t now_ms);
uint8_t game_presented_channel(const game_t *self, uint32_t now_ms);
void game_set_timeout(game_t *self, uint32_t timeout_ms);
bool game_active(const game_t *self);
uint32_t game_hits(const game_t *self);
uint32_t game_errors(const game_t *self);

#endif
