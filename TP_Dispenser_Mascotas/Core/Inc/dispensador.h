#ifndef DISPENSADOR_H
#define DISPENSADOR_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    DISPENSADOR_DISPONIBLE,
    DISPENSADOR_ENTREGANDO,
    DISPENSADOR_BLOQUEADO
} estado_dispensador_t;

typedef struct {
    uint16_t maximo_porciones;
    uint32_t ventana_ms;
    uint32_t entrega_ms;
} configuracion_dispensador_t;

typedef struct {
    configuracion_dispensador_t configuracion;
    estado_dispensador_t estado;
    uint32_t inicio_ventana_ms;
    uint32_t inicio_entrega_ms;
    uint16_t porciones_en_ventana;
    uint32_t entregadas;
    uint32_t rechazadas;
} dispensador_t;

bool dispensador_inicializar(dispensador_t *dispensador, configuracion_dispensador_t configuracion, uint32_t ahora_ms);
bool dispensador_solicitar(dispensador_t *dispensador, uint32_t ahora_ms);
void dispensador_actualizar(dispensador_t *dispensador, uint32_t ahora_ms);
void dispensador_establecer_limite(dispensador_t *dispensador, uint16_t maximo_porciones);
estado_dispensador_t dispensador_estado(const dispensador_t *dispensador);
uint32_t dispensador_entregadas(const dispensador_t *dispensador);
uint32_t dispensador_rechazadas(const dispensador_t *dispensador);

#endif
