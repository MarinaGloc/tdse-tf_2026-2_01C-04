/* filtro_boton.c
- Filtro antirrebote (debounce) por software para pulsadores mecanicos.
- Detecta flancos de presion validos solo cuando la entrada se mantiene estable durante ANTIRREBOTE_MS.
*/

#include "filtro_boton.h"

#define ANTIRREBOTE_MS 20u

void filtro_boton_inicializar(filtro_boton_t *filtro, bool presionado, uint32_t ahora_ms)
{
    filtro->crudo = presionado;
    filtro->estable = presionado;
    filtro->cambio_ms = ahora_ms;
}

bool filtro_boton_actualizar(filtro_boton_t *filtro, bool presionado, uint32_t ahora_ms)
{
    if (presionado != filtro->crudo) {
        filtro->crudo = presionado;
        filtro->cambio_ms = ahora_ms;
    }
    if ((presionado != filtro->estable) && ((uint32_t)(ahora_ms - filtro->cambio_ms) >= ANTIRREBOTE_MS)) {
        filtro->estable = presionado;
        return presionado;
    }
    return false;
}
