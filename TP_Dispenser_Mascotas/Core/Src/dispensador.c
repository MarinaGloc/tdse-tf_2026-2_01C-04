/* dispensador.c
- Control de entrega de raciones y protecciones del dispensador de alimento.
- Administra el tiempo de accionamiento, el cupo maximo de porciones por ventana horaria y el bloqueo por humedad.
*/

#include "dispensador.h"

static bool transcurrio(uint32_t ahora, uint32_t desde, uint32_t duracion)
{
    return (uint32_t)(ahora - desde) >= duracion;
}

static void recalcular_estado(dispensador_t *dispensador)
{
    if (dispensador->bloqueado_humedad) {
        dispensador->estado = DISPENSADOR_BLOQUEADO;
    } else if (dispensador->entrega_en_curso) {
        dispensador->estado = DISPENSADOR_ENTREGANDO;
    } else {
        dispensador->estado = dispensador->porciones_en_ventana >= dispensador->configuracion.maximo_porciones
                               ? DISPENSADOR_BLOQUEADO : DISPENSADOR_DISPONIBLE;
    }
}

bool dispensador_inicializar(dispensador_t *dispensador, configuracion_dispensador_t configuracion, uint32_t ahora_ms)
{
    if ((dispensador == 0) || (configuracion.maximo_porciones == 0u) ||
        (configuracion.ventana_ms == 0u) || (configuracion.entrega_ms == 0u)) return false;
    *dispensador = (dispensador_t){0};
    dispensador->configuracion = configuracion;
    dispensador->estado = DISPENSADOR_DISPONIBLE;
    dispensador->inicio_ventana_ms = ahora_ms;
    return true;
}

void dispensador_actualizar(dispensador_t *dispensador, uint32_t ahora_ms)
{
    bool recalcular = false;
    if (transcurrio(ahora_ms, dispensador->inicio_ventana_ms, dispensador->configuracion.ventana_ms)) {
        dispensador->inicio_ventana_ms = ahora_ms;
        dispensador->porciones_en_ventana = 0u;
        recalcular = true;
    }
    if (dispensador->entrega_en_curso &&
        transcurrio(ahora_ms, dispensador->inicio_entrega_ms, dispensador->configuracion.entrega_ms)) {
        dispensador->entrega_en_curso = false;
        recalcular = true;
    }
    if (recalcular) recalcular_estado(dispensador);
}

void dispensador_establecer_limite(dispensador_t *dispensador, uint16_t maximo_porciones)
{
    if ((dispensador == 0) || (maximo_porciones == 0u)) return;
    dispensador->configuracion.maximo_porciones = maximo_porciones;
    recalcular_estado(dispensador);
}

void dispensador_establecer_humedad_segura(dispensador_t *dispensador, bool humedad_segura)
{
    if (dispensador == 0) return;
    dispensador->bloqueado_humedad = !humedad_segura;
    recalcular_estado(dispensador);
}

bool dispensador_solicitar(dispensador_t *dispensador, uint32_t ahora_ms)
{
    dispensador_actualizar(dispensador, ahora_ms);
    if (dispensador->estado != DISPENSADOR_DISPONIBLE) {
        dispensador->rechazadas++;
        return false;
    }
    if (dispensador->porciones_en_ventana >= dispensador->configuracion.maximo_porciones) {
        dispensador->rechazadas++;
        dispensador->estado = DISPENSADOR_BLOQUEADO;
        return false;
    }
    dispensador->porciones_en_ventana++;
    dispensador->entregadas++;
    dispensador->inicio_entrega_ms = ahora_ms;
    dispensador->entrega_en_curso = true;
    dispensador->estado = DISPENSADOR_ENTREGANDO;
    return true;
}

estado_dispensador_t dispensador_estado(const dispensador_t *dispensador) { return dispensador->estado; }
uint32_t dispensador_entregadas(const dispensador_t *dispensador) { return dispensador->entregadas; }
uint32_t dispensador_rechazadas(const dispensador_t *dispensador) { return dispensador->rechazadas; }
