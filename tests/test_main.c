#include "dispenser.h"
#include "game.h"
#include "sensors.h"
#include "button_filter.h"
#include <stdio.h>

#define CHECK(x) do { if (!(x)) { printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #x); return 1; } } while (0)

static int test_dispenser(void)
{
    dispenser_t d;
    dispenser_config_t cfg = {2u, 1000u, 100u};
    CHECK(dispenser_init(&d, cfg, 0u));
    CHECK(dispenser_request(&d, 0u));
    CHECK(!dispenser_request(&d, 1u));
    CHECK(dispenser_state(&d) == DISPENSER_DISPENSING);
    dispenser_update(&d, 100u);
    CHECK(dispenser_request(&d, 101u));
    dispenser_update(&d, 201u);
    CHECK(!dispenser_request(&d, 202u));
    CHECK(dispenser_delivered(&d) == 2u && dispenser_rejected(&d) == 2u);
    dispenser_update(&d, 1000u);
    CHECK(dispenser_state(&d) == DISPENSER_AVAILABLE);
    CHECK(dispenser_request(&d, 1001u));
    CHECK(!dispenser_init(&d, (dispenser_config_t){0u, 100u, 10u}, 0u));
    CHECK(!dispenser_init(&d, (dispenser_config_t){1u, 0u, 10u}, 0u));
    CHECK(dispenser_init(&d, (dispenser_config_t){1u, 32u, 40u}, UINT32_MAX - 15u));
    CHECK(dispenser_request(&d, UINT32_MAX - 15u));
    CHECK(!dispenser_request(&d, 0u));
    CHECK(dispenser_state(&d) == DISPENSER_DISPENSING);
    dispenser_update(&d, 16u);
    CHECK(dispenser_state(&d) == DISPENSER_DISPENSING);
    dispenser_update(&d, 25u);
    CHECK(dispenser_state(&d) == DISPENSER_AVAILABLE);
    return 0;
}

static int test_sensors(void)
{
    sensor_calibration_t normal = {1000u, 3000u};
    sensor_calibration_t inverse = {3000u, 1000u};
    CHECK(sensor_percent(1000u, normal) == 0u);
    CHECK(sensor_percent(2000u, normal) == 50u);
    CHECK(sensor_percent(4000u, normal) == 100u);
    CHECK(sensor_percent(3000u, inverse) == 0u);
    CHECK(sensor_percent(2000u, inverse) == 50u);
    CHECK(sensor_percent(1000u, inverse) == 100u);
    CHECK(sensor_percent(2000u, (sensor_calibration_t){1000u, 1000u}) == 0u);
    sensor_readings_t r;
    sensors_set_raw(&r, 123u, 456u);
    CHECK(r.level_raw == 123u && r.humidity_raw == 456u);
    return 0;
}

static int test_game(void)
{
    game_t g;
    CHECK(game_init(&g, (game_config_t){100u, 20u}));
    CHECK(!game_start(&g, 4u, 0u));
    CHECK(game_start(&g, 2u, 10u));
    CHECK(!game_start(&g, 1u, 11u));
    CHECK(game_update(&g, GAME_NO_BUTTON, 20u) == GAME_NO_REWARD);
    CHECK(game_update(&g, 2u, 30u) == GAME_REWARD);
    CHECK(game_hits(&g) == 1u);
    CHECK(game_update(&g, 2u, 31u) == GAME_NO_REWARD);
    CHECK(game_start(&g, 1u, 50u));
    CHECK(game_update(&g, 3u, 60u) == GAME_NO_REWARD);
    CHECK(game_errors(&g) == 1u);
    CHECK(game_start(&g, 0u, UINT32_MAX - 50u));
    CHECK(game_update(&g, GAME_NO_BUTTON, 60u) == GAME_NO_REWARD);
    CHECK(game_errors(&g) == 2u);
    CHECK(game_start(&g, 0u, 1000u));
    CHECK(game_update(&g, 0u, 1100u) == GAME_NO_REWARD);
    CHECK(game_hits(&g) == 1u && game_errors(&g) == 3u);
    return 0;
}

static int test_active_low_button_filter(void)
{
    button_filter_t b;
    button_filter_init(&b, false, 0u);
    CHECK(!button_filter_update(&b, false, 50u));
    CHECK(!button_filter_update(&b, true, 51u));
    CHECK(!button_filter_update(&b, true, 70u));
    CHECK(button_filter_update(&b, true, 71u));
    CHECK(!button_filter_update(&b, true, 100u));
    CHECK(!button_filter_update(&b, false, 101u));
    CHECK(!button_filter_update(&b, false, 121u));
    return 0;
}

int main(void)
{
    CHECK(test_dispenser() == 0);
    CHECK(test_sensors() == 0);
    CHECK(test_game() == 0);
    CHECK(test_active_low_button_filter() == 0);
    puts("all firmware domain tests passed");
    return 0;
}
