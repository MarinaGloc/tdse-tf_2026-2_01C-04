/* indicador_juego.c
- Controla la visualizacion temporal en los LEDs del juego tras una pulsacion del usuario.
- Muestra primero el canal presionado y luego, si corresponde, el LED de resultado (acierto o error).
*/

#include "indicador_juego.h"

void indicador_juego_iniciar(indicador_juego_t *indicador, uint8_t canal_pulsado,
                             uint8_t canal_resultado, uint32_t duracion_resultado_ms,
                             uint32_t ahora_ms)
{
    if (indicador == 0) return;
    indicador->inicio_ms = ahora_ms;
    indicador->canal_pulsado = canal_pulsado;
    indicador->canal_resultado = canal_resultado;
    indicador->duracion_resultado_ms = duracion_resultado_ms;
    indicador->duracion_pulsado_ms = canal_pulsado < JUEGO_CANTIDAD_CANALES
                                     ? INDICADOR_PULSADO_MS : 0u;
}

uint8_t indicador_juego_canal(const indicador_juego_t *indicador, uint32_t ahora_ms)
{
    uint32_t transcurrido_ms;
    if (indicador == 0) return JUEGO_SIN_BOTON;
    transcurrido_ms = (uint32_t)(ahora_ms - indicador->inicio_ms);
    if (transcurrido_ms < indicador->duracion_pulsado_ms) return indicador->canal_pulsado;
    transcurrido_ms -= indicador->duracion_pulsado_ms;
    if (transcurrido_ms < indicador->duracion_resultado_ms) return indicador->canal_resultado;
    return JUEGO_SIN_BOTON;
}
