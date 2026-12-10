/* configuracion.c
- Valores por defecto y validacion de rangos de los parametros del sistema.
- Verifica que el tiempo de respuesta, la dificultad y el limite de premios esten dentro de limites seguros.
(Esto aun no fue testeado)
*/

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
