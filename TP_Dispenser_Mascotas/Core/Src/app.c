#include "app.h"
#include "dispenser.h"
#include "game.h"
#include "sensors.h"
#include "button_filter.h"
#include "bluetooth_uart.h"
#include "protocol.h"
#include "settings_flash.h"

#define BUTTON_DEBOUNCE_MS 20u
#define CHALLENGE_INTERVAL_MS 2000u
#define SENSOR_SAMPLE_MS 250u

static game_t game;
static dispenser_t dispenser;
static sensor_readings_t readings;
static settings_t settings;
static uint32_t last_challenge_ms;
static uint32_t last_sensor_ms;
static button_filter_t button_filters[GAME_CHANNEL_COUNT];
static button_filter_t b1_filter;
static bool adc_pending;
static uint8_t adc_channel;
static uint32_t adc_started_ms;
static const uint16_t button_pins[GAME_CHANNEL_COUNT] = {GAME_BUTTON_1_Pin, GAME_BUTTON_2_Pin, GAME_BUTTON_3_Pin, GAME_BUTTON_4_Pin};
static const uint16_t led_pins[GAME_CHANNEL_COUNT] = {GAME_LED_1_Pin, GAME_LED_2_Pin, GAME_LED_3_Pin, GAME_LED_4_Pin};

static bool save_settings(const settings_t *value, void *context)
{
    (void)context;
    return settings_flash_save(value);
}

static void bluetooth_update(void)
{
    char command[80]; char response[100];
    if (bluetooth_uart_poll_line(command,sizeof command)) {
        protocol_stats_t stats={game_hits(&game),game_errors(&game),dispenser_delivered(&dispenser),dispenser_rejected(&dispenser)};
        (void)protocol_execute(command,&settings,stats,save_settings,0,response,sizeof response);
        game_set_timeout(&game,settings.response_timeout_ms);
        dispenser.config.max_portions=settings.reward_limit;
        (void)bluetooth_uart_send_line(response);
    }
}

static void adc_update(uint32_t now_ms)
{
    if (adc_pending) {
        if ((ADC1->SR & ADC_SR_EOC) != 0u) {
            uint16_t value = (uint16_t)ADC1->DR;
            if (adc_channel == 0u) readings.level_raw = value; else readings.humidity_raw = value;
            adc_channel ^= 1u;
            adc_pending = false;
            last_sensor_ms = now_ms;
        } else if ((uint32_t)(now_ms - adc_started_ms) >= 5u) {
            adc_pending = false;
        }
        return;
    }
    if ((uint32_t)(now_ms - last_sensor_ms) < SENSOR_SAMPLE_MS) return;
    ADC1->SQR3 = adc_channel;
    ADC1->CR2 |= ADC_CR2_ADON | ADC_CR2_SWSTART;
    adc_started_ms = now_ms;
    adc_pending = true;
}

void app_init(void)
{
    if (!settings_flash_load(&settings)) settings_defaults(&settings);
    (void)game_init(&game, (game_config_t){settings.response_timeout_ms});
    (void)dispenser_init(&dispenser, (dispenser_config_t){settings.reward_limit, 3600000u, 1000u}, HAL_GetTick());
    uint32_t now_ms = HAL_GetTick();
    for (uint8_t i = 0u; i < GAME_CHANNEL_COUNT; ++i) {
        button_filter_init(&button_filters[i], HAL_GPIO_ReadPin(GPIOC, button_pins[i]) == GPIO_PIN_RESET, now_ms);
    }
    button_filter_init(&b1_filter, HAL_GPIO_ReadPin(B1_GPIO_Port, B1_Pin) == GPIO_PIN_RESET, now_ms);
}

void app_update(uint32_t now_ms)
{
    uint8_t sequence[GAME_MAX_SEQUENCE];
    uint8_t pressed = GAME_NO_BUTTON;
    bluetooth_update();
    for (uint8_t i = 0u; i < GAME_CHANNEL_COUNT; ++i) {
        bool raw = HAL_GPIO_ReadPin(GPIOC, button_pins[i]) == GPIO_PIN_RESET;
        if (button_filter_update(&button_filters[i], raw, now_ms)) pressed = i;
    }

    if (!game_active(&game) && ((uint32_t)(now_ms - last_challenge_ms) >= CHALLENGE_INTERVAL_MS)) {
        for (uint8_t i=0u;i<settings.difficulty;i++) sequence[i]=(uint8_t)(((now_ms>>(i*3u))+(uint32_t)(i*5u))%3u);
        (void)game_start_sequence(&game,sequence,settings.difficulty,now_ms);
        last_challenge_ms = now_ms;
    }
    if (game_update(&game, pressed, now_ms) == GAME_REWARD) (void)dispenser_request(&dispenser, now_ms);

    bool b1_pressed = HAL_GPIO_ReadPin(B1_GPIO_Port, B1_Pin) == GPIO_PIN_RESET;
    if (button_filter_update(&b1_filter, b1_pressed, now_ms)) (void)app_request_scheduled(now_ms);
    dispenser_update(&dispenser, now_ms);

    for (uint8_t i = 0u; i < GAME_CHANNEL_COUNT; ++i) {
        GPIO_PinState on = game_presented_channel(&game,now_ms)==i ? GPIO_PIN_SET : GPIO_PIN_RESET;
        HAL_GPIO_WritePin(GPIOC, led_pins[i], on);
    }

    dispenser_state_t state = dispenser_state(&dispenser);
    HAL_GPIO_WritePin(RGB_GREEN_GPIO_Port, RGB_GREEN_Pin, state == DISPENSER_AVAILABLE ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(RGB_BLUE_GPIO_Port, RGB_BLUE_Pin, GPIO_PIN_RESET);
    TIM3->CCR3 = state == DISPENSER_DISPENSING ? (now_ms % 1000u) : (state == DISPENSER_BLOCKED ? 999u : 0u);

    adc_update(now_ms);
}

bool app_request_scheduled(uint32_t now_ms) { return dispenser_request(&dispenser, now_ms); }
uint32_t app_hits(void) { return game_hits(&game); }
uint32_t app_errors(void) { return game_errors(&game); }
uint32_t app_portions(void) { return dispenser_delivered(&dispenser); }
uint32_t app_rejected(void) { return dispenser_rejected(&dispenser); }
uint16_t app_level_raw(void) { return readings.level_raw; }
uint16_t app_humidity_raw(void) { return readings.humidity_raw; }
uint8_t app_level_percent(void) { return sensor_percent(readings.level_raw, (sensor_calibration_t){500u, 3500u}); }
uint8_t app_humidity_percent(void) { return sensor_percent(readings.humidity_raw, (sensor_calibration_t){3500u, 500u}); }
