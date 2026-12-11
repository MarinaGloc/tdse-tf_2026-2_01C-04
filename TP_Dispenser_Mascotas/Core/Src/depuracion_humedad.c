/* depuracion_humedad.c
- Envio no bloqueante de mensajes de diagnostico sobre humedad.
- Transmite el mensaje caracter por caracter en cada ciclo sin frenar la ejecucion principal.
*/

#include "depuracion_humedad.h"

#include "main.h"

#include <stdio.h>

static char mensaje[64];
static bool mensaje_pendiente;

static bool depurador_conectado(void)
{
    return (CoreDebug->DHCSR & CoreDebug_DHCSR_C_DEBUGEN_Msk) != 0u;
}

static void semihosting_escribir(const char *texto)
{
    register uint32_t operacion asm("r0") = 0x04u; /* SYS_WRITE0 */
    register const char *argumento asm("r1") = texto;

    __asm volatile ("bkpt 0xAB"
                    : "+r" (operacion)
                    : "r" (argumento)
                    : "memory");
}

void depuracion_humedad_solicitar(uint8_t humedad_pct, bool estado_bueno)
{
    int longitud;
    longitud = snprintf(mensaje, sizeof mensaje, "Humedad: %u%% - Estado: %s\r\n",
                        (unsigned)humedad_pct, estado_bueno ? "BUENO" : "HUMEDO");
    if (longitud < 0) {
        mensaje_pendiente = false;
        return;
    }
    mensaje[sizeof mensaje - 1u] = '\0';
    mensaje_pendiente = true;
}

void depuracion_humedad_actualizar(void)
{
    if (!mensaje_pendiente) return;

    mensaje_pendiente = false;
    if (depurador_conectado()) semihosting_escribir(mensaje);
}
