#ifndef JUEGO_H
#define JUEGO_H

#include <stdbool.h>
#include <stdint.h>

#define JUEGO_CANTIDAD_CANALES 3u
#define JUEGO_MAXIMO_SECUENCIA 3u
#define JUEGO_LED_ENCENDIDO_MS 1500u
#define JUEGO_PAUSA_LED_MS 500u
#define JUEGO_CONFIRMACION_CORRECTA_MS 300u
#define JUEGO_SIN_BOTON 0xFFu

typedef enum {
    JUEGO_SIN_EVENTO = 0,
    JUEGO_BOTON_CORRECTO,
    JUEGO_PREMIO,
    JUEGO_ERROR,
    JUEGO_TIEMPO_AGOTADO
} resultado_juego_t;
typedef enum {
    JUEGO_INACTIVO = 0,
    JUEGO_PRESENTANDO,
    JUEGO_ESPERANDO_ENTRADA,
    JUEGO_CONFIRMACION_CORRECTA
} estado_juego_t;
typedef struct { uint32_t tiempo_respuesta_ms; } configuracion_juego_t;

typedef struct {
    configuracion_juego_t configuracion;
    estado_juego_t estado;
    uint8_t secuencia[JUEGO_MAXIMO_SECUENCIA];
    uint8_t longitud_secuencia;
    uint8_t indice_entrada;
    uint32_t inicio_estado_ms;
    uint32_t inicio_respuesta_ms;
    uint32_t aciertos;
    uint32_t errores;
} juego_t;

bool juego_inicializar(juego_t *juego, configuracion_juego_t configuracion);
bool juego_iniciar_secuencia(juego_t *juego, const uint8_t *secuencia, uint8_t longitud, uint32_t ahora_ms);
resultado_juego_t juego_actualizar(juego_t *juego, uint8_t boton_presionado, uint32_t ahora_ms);
uint8_t juego_canal_presentado(const juego_t *juego, uint32_t ahora_ms);
void juego_establecer_tiempo(juego_t *juego, uint32_t tiempo_ms);
bool juego_activo(const juego_t *juego);
uint32_t juego_aciertos(const juego_t *juego);
uint32_t juego_errores(const juego_t *juego);

#endif
