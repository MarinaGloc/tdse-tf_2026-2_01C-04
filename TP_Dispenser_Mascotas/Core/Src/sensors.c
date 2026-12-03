#include "sensors.h"

uint8_t sensor_percent(uint16_t raw, sensor_calibration_t c)
{
    if (c.dry == c.wet) return 0u;
    if (c.dry < c.wet) {
        if (raw <= c.dry) return 0u;
        if (raw >= c.wet) return 100u;
        return (uint8_t)(((uint32_t)(raw - c.dry) * 100u) / (uint32_t)(c.wet - c.dry));
    }
    if (raw >= c.dry) return 0u;
    if (raw <= c.wet) return 100u;
    return (uint8_t)(((uint32_t)(c.dry - raw) * 100u) / (uint32_t)(c.dry - c.wet));
}

void sensors_set_raw(sensor_readings_t *r, uint16_t level_raw, uint16_t humidity_raw)
{
    r->level_raw = level_raw;
    r->humidity_raw = humidity_raw;
}
