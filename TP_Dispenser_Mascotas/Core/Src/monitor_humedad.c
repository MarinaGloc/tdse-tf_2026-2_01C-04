/* monitor_humedad.c
- Controla el envio de notificaciones por cambio de estado en la humedad del alimento.
- Evita repetir avisos si la condicion del alimento (bueno o humedo) no cambio respecto al ultimo informe.
*/

#include "monitor_humedad.h"

bool monitor_humedad_necesita_informe(const monitor_humedad_t *monitor, bool estado_bueno)
{
    if (monitor == 0) return false;
    return !monitor->inicializado || monitor->ultimo_estado_bueno != estado_bueno;
}

void monitor_humedad_confirmar_informe(monitor_humedad_t *monitor, bool estado_bueno)
{
    if (monitor == 0) return;
    monitor->inicializado = true;
    monitor->ultimo_estado_bueno = estado_bueno;
}
