#ifndef SENSORS_H
#define SENSORS_H

#include <stdint.h>

typedef struct { uint16_t dry; uint16_t wet; } sensor_calibration_t;
typedef struct { uint16_t level_raw; uint16_t humidity_raw; } sensor_readings_t;

uint8_t sensor_percent(uint16_t raw, sensor_calibration_t calibration);
void sensors_set_raw(sensor_readings_t *readings, uint16_t level_raw, uint16_t humidity_raw);

#endif
