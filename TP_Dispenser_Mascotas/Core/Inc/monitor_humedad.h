#ifndef MONITOR_HUMEDAD_H
#define MONITOR_HUMEDAD_H

#include <stdbool.h>

typedef struct {
    bool inicializado;
    bool ultimo_estado_bueno;
} monitor_humedad_t;

bool monitor_humedad_necesita_informe(const monitor_humedad_t *monitor, bool estado_bueno);
void monitor_humedad_confirmar_informe(monitor_humedad_t *monitor, bool estado_bueno);

#endif
