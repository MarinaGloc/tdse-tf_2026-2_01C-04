#include "dispenser.h"
#include "game.h"
#include "sensors.h"
#include "button_filter.h"
#include "protocol.h"
#include "settings_store.h"
#include <string.h>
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
    const uint8_t sequence[3] = {2u, 1u, 2u};
    CHECK(game_init(&g, (game_config_t){100u}));
    CHECK(!game_start_sequence(&g, sequence, 0u, 0u));
    CHECK(!game_start_sequence(&g, sequence, 4u, 0u));
    CHECK(game_start_sequence(&g, sequence, 3u, 10u));
    CHECK(game_presented_channel(&g, 10u) == 2u);
    CHECK(game_presented_channel(&g, 509u) == 2u);
    CHECK(game_presented_channel(&g, 510u) == GAME_NO_BUTTON);
    CHECK(game_presented_channel(&g, 760u) == 1u);
    CHECK(game_presented_channel(&g, 1510u) == 2u);
    CHECK(game_presented_channel(&g, 2260u) == GAME_NO_BUTTON);
    CHECK(game_update(&g, 2u, 2260u) == GAME_NO_REWARD);
    CHECK(game_update(&g, 1u, 2359u) == GAME_NO_REWARD);
    CHECK(game_update(&g, 2u, 2458u) == GAME_REWARD);
    CHECK(game_hits(&g) == 1u);
    CHECK(game_start_sequence(&g, sequence, 2u, 3000u));
    CHECK(game_update(&g, 2u, 4500u) == GAME_NO_REWARD);
    CHECK(game_update(&g, 3u, 4501u) == GAME_NO_REWARD);
    CHECK(game_errors(&g) == 1u);
    CHECK(game_start_sequence(&g, sequence, 1u, UINT32_MAX - 500u));
    CHECK(game_update(&g, 2u, 348u) == GAME_REWARD);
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

static bool save_ok(const settings_t *settings, void *context) { (void)settings; *(bool *)context=true; return true; }
static int test_settings_and_protocol(void)
{
    settings_t s, decoded; uint8_t record[SETTINGS_RECORD_SIZE]; char out[100]; bool saved=false;
    settings_defaults(&s); CHECK(settings_valid(&s)); CHECK(settings_store_encode(&s,record,sizeof record));
    CHECK(settings_store_decode(record,sizeof record,&decoded)); CHECK(decoded.difficulty==2u && decoded.reward_limit==5u);
    record[8]^=1u; CHECK(!settings_store_decode(record,sizeof record,&decoded));
    CHECK(protocol_execute("SET DIFFICULTY 3",&s,(protocol_stats_t){0},save_ok,&saved,out,sizeof out)==2u); CHECK(strcmp(out,"OK")==0 && s.difficulty==3u);
    (void)protocol_execute("SET TIMEOUT 999",&s,(protocol_stats_t){0},save_ok,&saved,out,sizeof out); CHECK(strcmp(out,"ERROR RANGE")==0);
    (void)protocol_execute("GET STATS",&s,(protocol_stats_t){1u,2u,3u,4u},save_ok,&saved,out,sizeof out); CHECK(strcmp(out,"STATS HITS=1 ERRORS=2 PORTIONS=3 REJECTED=4")==0);
    (void)protocol_execute("SAVE",&s,(protocol_stats_t){0},save_ok,&saved,out,sizeof out); CHECK(saved && strcmp(out,"OK")==0);
    return 0;
}

int main(void)
{
    CHECK(test_dispenser() == 0);
    CHECK(test_sensors() == 0);
    CHECK(test_game() == 0);
    CHECK(test_active_low_button_filter() == 0);
    CHECK(test_settings_and_protocol() == 0);
    puts("all firmware domain tests passed");
    return 0;
}
