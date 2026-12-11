/* juego.c  
 * Juego estilo Simon dice para el dispensador de mascotas.
 * Pasa por una secuencia de botones y espera que el usuario los presione en el mismo orden.
*/

#include "juego.h"

#include <string.h>

#define PASO_PRESENTACION_MS (JUEGO_LED_ENCENDIDO_MS + JUEGO_PAUSA_LED_MS)

static void avanzar_presentacion(juego_t *juego, uint32_t ahora_ms)
{
    uint32_t duracion_ms;
    if ((juego == 0) || (juego->estado != JUEGO_PRESENTANDO)) return;
    duracion_ms = ((uint32_t)juego->longitud_secuencia - 1u) * PASO_PRESENTACION_MS + JUEGO_LED_ENCENDIDO_MS; // Duración total de la presentación de la secuencia
    if ((uint32_t)(ahora_ms - juego->inicio_estado_ms) >= duracion_ms) {
        juego->estado = JUEGO_ESPERANDO_ENTRADA;
        juego->inicio_respuesta_ms = juego->inicio_estado_ms + duracion_ms;
    }
}

bool juego_inicializar(juego_t *juego, configuracion_juego_t configuracion)
{
    if ((juego == 0) || (configuracion.tiempo_respuesta_ms == 0u)) return false;
    *juego = (juego_t){0};
    juego->configuracion = configuracion;
    return true;
}

bool juego_iniciar_secuencia(juego_t *juego, const uint8_t *secuencia, uint8_t longitud, uint32_t ahora_ms)
{
    uint8_t i;
    if ((juego == 0) || (secuencia == 0) || (juego->estado != JUEGO_INACTIVO) ||
        (longitud == 0u) || (longitud > JUEGO_MAXIMO_SECUENCIA)) return false;
    for (i=0u; i<longitud; i++) if (secuencia[i] >= JUEGO_CANTIDAD_CANALES) return false;
    memcpy(juego->secuencia, secuencia, longitud);
    juego->longitud_secuencia = longitud;
    juego->indice_entrada = 0u;
    juego->inicio_estado_ms = ahora_ms;
    juego->estado = JUEGO_PRESENTANDO;
    return true;
}

resultado_juego_t juego_actualizar(juego_t *juego, uint8_t boton_presionado, uint32_t ahora_ms)
{
    /**
     *          Evento resultante para que el modulo superior (app) actue:
     *         - JUEGO_SIN_EVENTO:      Mantener estado actual.
     *         - JUEGO_BOTON_CORRECTO:  Paso intermedio acertado; dar feedback visual/sonoro
     *                                  breve antes de esperar el siguiente boton.
     *         - JUEGO_PREMIO:          Secuencia completa acertada; activar dispensador
     *                                  de alimento y actualizar estadisticas/LEDs.
     *         - JUEGO_ERROR:           Se presiono un boton incorrecto; abortar partida,
     *                                  indicar fallo y contabilizar error.
     *         - JUEGO_TIEMPO_AGOTADO:  Vencio el tiempo limite de respuesta; abortar
     *                                  partida, indicar fallo y contabilizar error.
     */
    if (juego == 0) return JUEGO_SIN_EVENTO;
    avanzar_presentacion(juego, ahora_ms);
    if (juego->estado == JUEGO_CONFIRMACION_CORRECTA) {
        if ((uint32_t)(ahora_ms - juego->inicio_estado_ms) < JUEGO_CONFIRMACION_CORRECTA_MS)
            return JUEGO_SIN_EVENTO;
        juego->estado = JUEGO_ESPERANDO_ENTRADA;
        juego->inicio_respuesta_ms = juego->inicio_estado_ms + JUEGO_CONFIRMACION_CORRECTA_MS;
    }
    if (juego->estado != JUEGO_ESPERANDO_ENTRADA) return JUEGO_SIN_EVENTO;
    if ((uint32_t)(ahora_ms - juego->inicio_respuesta_ms) >= juego->configuracion.tiempo_respuesta_ms) {
        juego->estado = JUEGO_INACTIVO;
        juego->errores++;
        return JUEGO_TIEMPO_AGOTADO;
    }
    if (boton_presionado >= JUEGO_CANTIDAD_CANALES) return JUEGO_SIN_EVENTO;
    if (boton_presionado != juego->secuencia[juego->indice_entrada]) {
        juego->estado = JUEGO_INACTIVO;
        juego->errores++;
        return JUEGO_ERROR;
    }
    juego->indice_entrada++;
    if (juego->indice_entrada == juego->longitud_secuencia) {
        juego->estado = JUEGO_INACTIVO;
        juego->aciertos++;
        return JUEGO_PREMIO;
    }
    juego->estado = JUEGO_CONFIRMACION_CORRECTA;
    juego->inicio_estado_ms = ahora_ms;
    return JUEGO_BOTON_CORRECTO;
}

uint8_t juego_canal_presentado(const juego_t *juego, uint32_t ahora_ms)
{
    uint32_t transcurrido_ms;
    uint32_t posicion;
    if ((juego == 0) || (juego->estado != JUEGO_PRESENTANDO)) return JUEGO_SIN_BOTON;
    transcurrido_ms = (uint32_t)(ahora_ms - juego->inicio_estado_ms);
    posicion = transcurrido_ms / PASO_PRESENTACION_MS;
    if ((posicion >= juego->longitud_secuencia) ||
        ((transcurrido_ms % PASO_PRESENTACION_MS) >= JUEGO_LED_ENCENDIDO_MS)) return JUEGO_SIN_BOTON;
    return juego->secuencia[posicion];
}

void juego_establecer_tiempo(juego_t *juego, uint32_t tiempo_ms)
{
    if ((juego != 0) && (tiempo_ms > 0u)) juego->configuracion.tiempo_respuesta_ms = tiempo_ms;
}

bool juego_activo(const juego_t *juego) { return (juego != 0) && (juego->estado != JUEGO_INACTIVO); }
uint32_t juego_aciertos(const juego_t *juego) { return juego == 0 ? 0u : juego->aciertos; }
uint32_t juego_errores(const juego_t *juego) { return juego == 0 ? 0u : juego->errores; }
