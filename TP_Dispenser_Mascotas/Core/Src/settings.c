#include "settings.h"

void settings_defaults(settings_t *settings)
{
    if (settings != 0) *settings = (settings_t){30000u, 2u, 5u};
}

bool settings_valid(const settings_t *settings)
{
    return (settings != 0) && (settings->response_timeout_ms >= 1000u) &&
           (settings->response_timeout_ms <= 60000u) &&
           (settings->difficulty >= 1u) && (settings->difficulty <= 3u) &&
           (settings->reward_limit >= 1u) && (settings->reward_limit <= 100u);
}
