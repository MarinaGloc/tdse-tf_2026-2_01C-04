#include "configuracion.h"

void configuracion_predeterminada(configuracion_t *configuracion)
{
    if (configuracion != 0) *configuracion = (configuracion_t){30000u, 2u, 5u};
}

bool configuracion_valida(const configuracion_t *configuracion)
{
    return (configuracion != 0) && (configuracion->tiempo_respuesta_ms >= 1000u) &&
           (configuracion->tiempo_respuesta_ms <= 60000u) &&
           (configuracion->dificultad >= 1u) && (configuracion->dificultad <= 3u) &&
           (configuracion->limite_premios >= 1u) && (configuracion->limite_premios <= 100u);
}
