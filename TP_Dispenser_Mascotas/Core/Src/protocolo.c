/* protocolo.c
- Interprete de comandos de texto recibidos por Bluetooth desde la aplicacion movil.
- Permite consultar configuracion, estadisticas y sensores, modificar parametros y guardar en Flash.
    (Esto aun queda por ser testeado)
*/

#include "protocolo.h"

#include <stdio.h>
#include <string.h>

static bool convertir_numero(const char *texto, uint32_t *valor)
{
    uint32_t resultado = 0u;
    if ((texto == 0) || (*texto == '\0')) return false;
    while (*texto != '\0') {
        uint32_t digito;
        if ((*texto < '0') || (*texto > '9')) return false;
        digito = (uint32_t)(*texto - '0');
        if ((resultado > 429496729u) || ((resultado == 429496729u) && (digito > 5u))) return false;
        resultado = resultado * 10u + digito;
        texto++;
    }
    *valor = resultado;
    return true;
}

static size_t responder(char *salida, size_t capacidad, const char *formato,
                        uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    int cantidad;
    if ((salida == 0) || (capacidad == 0u)) return 0u;
    cantidad = snprintf(salida, capacidad, formato, (unsigned long)a, (unsigned long)b,
                        (unsigned long)c, (unsigned long)d);
    return cantidad < 0 ? 0u : ((size_t)cantidad < capacidad ? (size_t)cantidad : capacidad - 1u);
}

size_t protocolo_ejecutar(const char *comando, configuracion_t *configuracion,
                          estadisticas_protocolo_t estadisticas, sensores_protocolo_t sensores,
                          funcion_guardar_configuracion_t guardar, void *contexto,
                          char *respuesta, size_t capacidad)
{
    uint32_t valor;
    configuracion_t candidata;
    if ((comando == 0) || (configuracion == 0)) return responder(respuesta, capacidad, "ERROR COMANDO", 0,0,0,0);
    if (strcmp(comando, "OBTENER CONFIGURACION") == 0)
        return responder(respuesta, capacidad, "CONFIGURACION TIEMPO=%lu DIFICULTAD=%lu LIMITE=%lu",
                         configuracion->tiempo_respuesta_ms, configuracion->dificultad, configuracion->limite_premios, 0);
    if (strcmp(comando, "OBTENER ESTADISTICAS") == 0)
        return responder(respuesta, capacidad, "ESTADISTICAS ACIERTOS=%lu ERRORES=%lu PORCIONES=%lu RECHAZADAS=%lu",
                         estadisticas.aciertos, estadisticas.errores, estadisticas.porciones, estadisticas.rechazadas);
    if (strcmp(comando, "OBTENER SENSORES") == 0)
        return responder(respuesta, capacidad,
                         sensores.buen_estado ? "SENSORES NIVEL=%lu HUMEDAD=%lu ESTADO=BUENO" :
                                                "SENSORES NIVEL=%lu HUMEDAD=%lu ESTADO=HUMEDO",
                         sensores.nivel_pct, sensores.humedad_pct, 0, 0);
    if (strcmp(comando, "GUARDAR") == 0)
        return responder(respuesta, capacidad,
                         (guardar != 0 && guardar(configuracion, contexto)) ? "BIEN" : "ERROR FLASH", 0,0,0,0);

    candidata = *configuracion;
    if (strncmp(comando, "ESTABLECER TIEMPO ", 18u) == 0) {
        if (!convertir_numero(comando + 18, &valor)) goto rango_invalido;
        candidata.tiempo_respuesta_ms = valor;
    } else if (strncmp(comando, "ESTABLECER DIFICULTAD ", 22u) == 0) {
        if (!convertir_numero(comando + 22, &valor) || valor > 255u) goto rango_invalido;
        candidata.dificultad = (uint8_t)valor;
    } else if (strncmp(comando, "ESTABLECER LIMITE ", 18u) == 0) {
        if (!convertir_numero(comando + 18, &valor) || valor > 65535u) goto rango_invalido;
        candidata.limite_premios = (uint16_t)valor;
    } else {
        return responder(respuesta, capacidad, "ERROR COMANDO", 0,0,0,0);
    }
    if (!configuracion_valida(&candidata)) goto rango_invalido;
    *configuracion = candidata;
    return responder(respuesta, capacidad, "BIEN", 0,0,0,0);

rango_invalido:
    return responder(respuesta, capacidad, "ERROR RANGO", 0,0,0,0);
}
