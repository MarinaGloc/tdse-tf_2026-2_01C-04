/* depuracion_humedad.c
- Envio no bloqueante de mensajes de diagnostico sobre humedad.
- Transmite el mensaje caracter por caracter en cada ciclo sin frenar la ejecucion principal.
*/

#include "depuracion_humedad.h"

#include "main.h"

#include <stdio.h>
#include <stddef.h>

static char mensaje[64];
static size_t longitud_mensaje;
static size_t indice_mensaje;

static bool itm_listo(void)
{
    return ((ITM->TCR & ITM_TCR_ITMENA_Msk) != 0u) &&
           ((ITM->TER & 1u) != 0u) && (ITM->PORT[0].u32 != 0u);
}

void depuracion_humedad_solicitar(uint8_t humedad_pct, bool estado_bueno)
{
    int longitud;
    longitud = snprintf(mensaje, sizeof mensaje, "Humedad: %u%% - Estado: %s\r\n",
                        (unsigned)humedad_pct, estado_bueno ? "BUENO" : "HUMEDO");
    if (longitud < 0) {
        longitud_mensaje = 0u;
        indice_mensaje = 0u;
        return;
    }
    if (longitud > (int)(sizeof mensaje - 1u)) longitud = (int)(sizeof mensaje - 1u);
    longitud_mensaje = (size_t)longitud;
    indice_mensaje = 0u;
}

void depuracion_humedad_actualizar(void)
{
    if ((indice_mensaje >= longitud_mensaje) || !itm_listo()) return;
    ITM->PORT[0].u8 = (uint8_t)mensaje[indice_mensaje++];
}
