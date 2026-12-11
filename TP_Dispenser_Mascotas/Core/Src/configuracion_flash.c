/* configuracion_flash.c
- Guarda y carga la configuracion en la memoria Flash del microcontrolador.
- Permite que los ajustes no se pierdan al apagar o reiniciar el equipo.
*/

#include "configuracion_flash.h"
#include "almacenamiento_configuracion.h"
#include "main.h"

#include <string.h>

#define DIRECCION_FLASH_CONFIGURACION 0x0801FC00u

bool configuracion_flash_cargar(configuracion_t *configuracion)
{
    return almacenamiento_configuracion_decodificar(
        (const uint8_t *)DIRECCION_FLASH_CONFIGURACION,
        TAMANIO_REGISTRO_CONFIGURACION, configuracion);
}

bool configuracion_flash_guardar(const configuracion_t *configuracion)
{
    uint8_t registro[TAMANIO_REGISTRO_CONFIGURACION];
    FLASH_EraseInitTypeDef borrado = {0};
    uint32_t error = 0u;
    uint32_t desplazamiento;
    bool correcto = true;
    if (!almacenamiento_configuracion_codificar(configuracion, registro, sizeof registro) ||
        HAL_FLASH_Unlock() != HAL_OK) return false;
    borrado.TypeErase = FLASH_TYPEERASE_PAGES;
    borrado.PageAddress = DIRECCION_FLASH_CONFIGURACION;
    borrado.NbPages = 1u;
    if (HAL_FLASHEx_Erase(&borrado, &error) != HAL_OK) correcto = false;
    for (desplazamiento=0u; correcto && desplazamiento<TAMANIO_REGISTRO_CONFIGURACION; desplazamiento+=2u) {
        uint16_t mitad = (uint16_t)registro[desplazamiento] | ((uint16_t)registro[desplazamiento+1u] << 8);
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD,
                              DIRECCION_FLASH_CONFIGURACION + desplazamiento, mitad) != HAL_OK) correcto = false;
    }
    (void)HAL_FLASH_Lock();
    return correcto && (memcmp((const void *)DIRECCION_FLASH_CONFIGURACION,
                               registro, TAMANIO_REGISTRO_CONFIGURACION) == 0);
}
