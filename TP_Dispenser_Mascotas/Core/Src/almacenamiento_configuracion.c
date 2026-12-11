/* almacenamiento_configuracion.c
- Convierte la configuracion a bytes para guardarla en Flash y la vuelve a leer al iniciar.
- Verifica que los datos guardados no esten dañados antes de usarlos.
*/

#include "almacenamiento_configuracion.h"

#include <string.h>

#define MARCA_CONFIGURACION 0x31544550u

static void poner32(uint8_t *p, uint32_t valor) { p[0]=(uint8_t)valor; p[1]=(uint8_t)(valor>>8); p[2]=(uint8_t)(valor>>16); p[3]=(uint8_t)(valor>>24); }
static void poner16(uint8_t *p, uint16_t valor) { p[0]=(uint8_t)valor; p[1]=(uint8_t)(valor>>8); }
static uint32_t obtener32(const uint8_t *p) { return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24); }
static uint16_t obtener16(const uint8_t *p) { return (uint16_t)((uint16_t)p[0]|((uint16_t)p[1]<<8)); }

static uint32_t calcular_crc32(const uint8_t *datos, size_t tamanio)
{
    uint32_t crc = 0xFFFFFFFFu;
    size_t i;
    uint8_t bit;
    for (i=0u; i<tamanio; i++) {
        crc ^= datos[i];
        for (bit=0u; bit<8u; bit++) crc=(crc>>1)^((crc&1u)?0xEDB88320u:0u);
    }
    return ~crc;
}

bool almacenamiento_configuracion_codificar(const configuracion_t *configuracion, uint8_t *registro, size_t tamanio)
{
    if (!configuracion_valida(configuracion) || (registro==0) || (tamanio<TAMANIO_REGISTRO_CONFIGURACION)) return false;
    memset(registro,0,TAMANIO_REGISTRO_CONFIGURACION);
    poner32(registro,MARCA_CONFIGURACION); poner16(registro+4,1u); poner16(registro+6,8u);
    poner32(registro+8,configuracion->tiempo_respuesta_ms); registro[12]=configuracion->dificultad;
    poner16(registro+14,configuracion->limite_premios); poner32(registro+16,calcular_crc32(registro,16u));
    return true;
}

bool almacenamiento_configuracion_decodificar(const uint8_t *registro, size_t tamanio, configuracion_t *configuracion)
{
    configuracion_t decodificada;
    if ((registro==0)||(configuracion==0)||(tamanio<TAMANIO_REGISTRO_CONFIGURACION)||
        (obtener32(registro)!=MARCA_CONFIGURACION)||(obtener16(registro+4)!=1u)||
        (obtener16(registro+6)!=8u)||(obtener32(registro+16)!=calcular_crc32(registro,16u))) return false;
    decodificada.tiempo_respuesta_ms=obtener32(registro+8);
    decodificada.dificultad=registro[12];
    decodificada.limite_premios=obtener16(registro+14);
    if (!configuracion_valida(&decodificada)) return false;
    *configuracion=decodificada;
    return true;
}
