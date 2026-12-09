#include "almacenamiento_configuracion.h"
#include "configuracion.h"
#include "dispensador.h"
#include "filtro_boton.h"
#include "indicador_juego.h"
#include "juego.h"
#include "monitor_humedad.h"
#include "protocolo.h"
#include "sensores.h"

#include <stdio.h>
#include <string.h>

#define VERIFICAR(x) do { if (!(x)) { printf("FALLO %s:%d: %s\n", __FILE__, __LINE__, #x); return 1; } } while (0)

static int probar_dispensador(void)
{
    dispensador_t dispensador;
    configuracion_dispensador_t configuracion = {2u, 1000u, 100u};
    VERIFICAR(dispensador_inicializar(&dispensador, configuracion, 0u));
    VERIFICAR(dispensador_solicitar(&dispensador, 0u));
    VERIFICAR(!dispensador_solicitar(&dispensador, 1u));
    VERIFICAR(dispensador_estado(&dispensador) == DISPENSADOR_ENTREGANDO);
    dispensador_actualizar(&dispensador, 100u);
    VERIFICAR(dispensador_solicitar(&dispensador, 101u));
    dispensador_actualizar(&dispensador, 201u);
    VERIFICAR(!dispensador_solicitar(&dispensador, 202u));
    VERIFICAR(dispensador_estado(&dispensador) == DISPENSADOR_BLOQUEADO);
    dispensador_establecer_limite(&dispensador, 3u);
    VERIFICAR(dispensador_estado(&dispensador) == DISPENSADOR_DISPONIBLE);
    VERIFICAR(dispensador_solicitar(&dispensador, 203u));
    dispensador_establecer_limite(&dispensador, 2u);
    VERIFICAR(dispensador_estado(&dispensador) == DISPENSADOR_ENTREGANDO);
    dispensador_actualizar(&dispensador, 303u);
    VERIFICAR(dispensador_estado(&dispensador) == DISPENSADOR_BLOQUEADO);
    VERIFICAR(dispensador_entregadas(&dispensador) == 3u && dispensador_rechazadas(&dispensador) == 2u);
    dispensador_actualizar(&dispensador, 1000u);
    VERIFICAR(dispensador_estado(&dispensador) == DISPENSADOR_DISPONIBLE);
    VERIFICAR(dispensador_solicitar(&dispensador, 1001u));
    VERIFICAR(!dispensador_inicializar(&dispensador, (configuracion_dispensador_t){0u, 100u, 10u}, 0u));
    VERIFICAR(!dispensador_inicializar(&dispensador, (configuracion_dispensador_t){1u, 0u, 10u}, 0u));
    VERIFICAR(dispensador_inicializar(&dispensador, (configuracion_dispensador_t){1u, 32u, 40u}, UINT32_MAX - 15u));
    VERIFICAR(dispensador_solicitar(&dispensador, UINT32_MAX - 15u));
    VERIFICAR(!dispensador_solicitar(&dispensador, 0u));
    VERIFICAR(dispensador_estado(&dispensador) == DISPENSADOR_ENTREGANDO);
    dispensador_actualizar(&dispensador, 16u);
    VERIFICAR(dispensador_estado(&dispensador) == DISPENSADOR_ENTREGANDO);
    dispensador_actualizar(&dispensador, 25u);
    VERIFICAR(dispensador_estado(&dispensador) == DISPENSADOR_DISPONIBLE);
    return 0;
}

static int probar_sensores(void)
{
    calibracion_sensor_t normal = {1000u, 3000u};
    calibracion_sensor_t inversa = {3000u, 1000u};
    lecturas_sensores_t lecturas;
    VERIFICAR(sensor_porcentaje(1000u, normal) == 0u);
    VERIFICAR(sensor_porcentaje(2000u, normal) == 50u);
    VERIFICAR(sensor_porcentaje(4000u, normal) == 100u);
    VERIFICAR(sensor_porcentaje(3000u, inversa) == 0u);
    VERIFICAR(sensor_porcentaje(2000u, inversa) == 50u);
    VERIFICAR(sensor_porcentaje(1000u, inversa) == 100u);
    VERIFICAR(sensor_porcentaje(2000u, (calibracion_sensor_t){1000u, 1000u}) == 0u);
    sensores_establecer_crudos(&lecturas, 123u, 456u);
    VERIFICAR(lecturas.nivel_crudo == 123u && lecturas.humedad_cruda == 456u);
    VERIFICAR(sensores_alimento_en_buen_estado(59u));
    VERIFICAR(sensores_alimento_en_buen_estado(60u));
    VERIFICAR(!sensores_alimento_en_buen_estado(61u));
    return 0;
}

static int probar_monitor_humedad(void)
{
    monitor_humedad_t monitor = {0};
    VERIFICAR(monitor_humedad_necesita_informe(&monitor, true));
    VERIFICAR(monitor_humedad_necesita_informe(&monitor, true));
    monitor_humedad_confirmar_informe(&monitor, true);
    VERIFICAR(!monitor_humedad_necesita_informe(&monitor, true));
    VERIFICAR(monitor_humedad_necesita_informe(&monitor, false));
    monitor_humedad_confirmar_informe(&monitor, false);
    VERIFICAR(!monitor_humedad_necesita_informe(&monitor, false));
    VERIFICAR(monitor_humedad_necesita_informe(&monitor, true));
    return 0;
}

static int probar_juego(void)
{
    juego_t juego;
    const uint8_t secuencia[3] = {2u, 1u, 2u};
    VERIFICAR(juego_inicializar(&juego, (configuracion_juego_t){100u}));
    VERIFICAR(!juego_iniciar_secuencia(&juego, secuencia, 0u, 0u));
    VERIFICAR(!juego_iniciar_secuencia(&juego, secuencia, 4u, 0u));
    VERIFICAR(juego_iniciar_secuencia(&juego, secuencia, 3u, 10u));
    VERIFICAR(juego_canal_presentado(&juego, 10u) == 2u);
    VERIFICAR(juego_canal_presentado(&juego, 1509u) == 2u);
    VERIFICAR(juego_canal_presentado(&juego, 1510u) == JUEGO_SIN_BOTON);
    VERIFICAR(juego_canal_presentado(&juego, 2010u) == 1u);
    VERIFICAR(juego_canal_presentado(&juego, 4010u) == 2u);
    VERIFICAR(juego_canal_presentado(&juego, 5510u) == JUEGO_SIN_BOTON);
    VERIFICAR(juego_actualizar(&juego, 2u, 5510u) == JUEGO_BOTON_CORRECTO);
    VERIFICAR(juego_actualizar(&juego, 1u, 5609u) == JUEGO_SIN_EVENTO);
    VERIFICAR(juego_actualizar(&juego, 1u, 5809u) == JUEGO_SIN_EVENTO);
    VERIFICAR(juego_actualizar(&juego, 1u, 5810u) == JUEGO_BOTON_CORRECTO);
    VERIFICAR(juego_actualizar(&juego, 2u, 6110u) == JUEGO_PREMIO);
    VERIFICAR(juego_aciertos(&juego) == 1u);
    VERIFICAR(juego_iniciar_secuencia(&juego, secuencia, 2u, 7000u));
    VERIFICAR(juego_actualizar(&juego, 2u, 10500u) == JUEGO_BOTON_CORRECTO);
    VERIFICAR(juego_actualizar(&juego, 0u, 10501u) == JUEGO_SIN_EVENTO);
    VERIFICAR(juego_actualizar(&juego, 0u, 10800u) == JUEGO_ERROR);
    VERIFICAR(juego_errores(&juego) == 1u);
    VERIFICAR(juego_iniciar_secuencia(&juego, secuencia, 1u, UINT32_MAX - 1499u));
    VERIFICAR(juego_actualizar(&juego, 2u, 0u) == JUEGO_PREMIO);
    VERIFICAR(juego_iniciar_secuencia(&juego, secuencia, 1u, 100u));
    VERIFICAR(juego_actualizar(&juego, 2u, 1700u) == JUEGO_TIEMPO_AGOTADO);
    return 0;
}

static int probar_filtro_boton_activo_bajo(void)
{
    filtro_boton_t boton;
    filtro_boton_inicializar(&boton, false, 0u);
    VERIFICAR(!filtro_boton_actualizar(&boton, false, 50u));
    VERIFICAR(!filtro_boton_actualizar(&boton, true, 51u));
    VERIFICAR(!filtro_boton_actualizar(&boton, true, 70u));
    VERIFICAR(filtro_boton_actualizar(&boton, true, 71u));
    VERIFICAR(!filtro_boton_actualizar(&boton, true, 100u));
    VERIFICAR(!filtro_boton_actualizar(&boton, false, 101u));
    VERIFICAR(!filtro_boton_actualizar(&boton, false, 121u));
    return 0;
}

static int probar_indicador_juego(void)
{
    indicador_juego_t indicador = {0};
    indicador_juego_iniciar(&indicador, 2u, JUEGO_SIN_BOTON, 0u, 1000u);
    VERIFICAR(indicador_juego_canal(&indicador, 1000u) == 2u);
    VERIFICAR(indicador_juego_canal(&indicador, 1299u) == 2u);
    VERIFICAR(indicador_juego_canal(&indicador, 1300u) == JUEGO_SIN_BOTON);

    indicador_juego_iniciar(&indicador, 0u, 1u, 500u, 1500u);
    VERIFICAR(indicador_juego_canal(&indicador, 1799u) == 0u);
    VERIFICAR(indicador_juego_canal(&indicador, 1800u) == 1u);
    VERIFICAR(indicador_juego_canal(&indicador, 2299u) == 1u);
    VERIFICAR(indicador_juego_canal(&indicador, 2300u) == JUEGO_SIN_BOTON);

    indicador_juego_iniciar(&indicador, 2u, 0u, 500u, 2000u);
    VERIFICAR(indicador_juego_canal(&indicador, 2299u) == 2u);
    VERIFICAR(indicador_juego_canal(&indicador, 2300u) == 0u);
    VERIFICAR(indicador_juego_canal(&indicador, 2799u) == 0u);
    VERIFICAR(indicador_juego_canal(&indicador, 2800u) == JUEGO_SIN_BOTON);

    indicador_juego_iniciar(&indicador, JUEGO_SIN_BOTON, 0u, 500u, UINT32_MAX - 99u);
    VERIFICAR(indicador_juego_canal(&indicador, UINT32_MAX - 99u) == 0u);
    VERIFICAR(indicador_juego_canal(&indicador, 399u) == 0u);
    VERIFICAR(indicador_juego_canal(&indicador, 400u) == JUEGO_SIN_BOTON);
    return 0;
}

static bool guardar_bien(const configuracion_t *configuracion, void *contexto)
{
    (void)configuracion;
    *(bool *)contexto = true;
    return true;
}

static int probar_configuracion_y_protocolo(void)
{
    configuracion_t configuracion, decodificada;
    uint8_t registro[TAMANIO_REGISTRO_CONFIGURACION];
    char salida[120];
    bool guardada = false;
    estadisticas_protocolo_t estadisticas = {1u, 2u, 3u, 4u};
    sensores_protocolo_t sensores = {75u, 20u, true};

    configuracion_predeterminada(&configuracion);
    VERIFICAR(configuracion_valida(&configuracion));
    VERIFICAR(almacenamiento_configuracion_codificar(&configuracion, registro, sizeof registro));
    VERIFICAR(almacenamiento_configuracion_decodificar(registro, sizeof registro, &decodificada));
    VERIFICAR(decodificada.dificultad == 2u && decodificada.limite_premios == 5u);
    registro[8] ^= 1u;
    VERIFICAR(!almacenamiento_configuracion_decodificar(registro, sizeof registro, &decodificada));

    VERIFICAR(protocolo_ejecutar("ESTABLECER DIFICULTAD 3", &configuracion, estadisticas, sensores,
                                guardar_bien, &guardada, salida, sizeof salida) == 4u);
    VERIFICAR(strcmp(salida, "BIEN") == 0 && configuracion.dificultad == 3u);
    (void)protocolo_ejecutar("ESTABLECER TIEMPO 999", &configuracion, estadisticas, sensores,
                            guardar_bien, &guardada, salida, sizeof salida);
    VERIFICAR(strcmp(salida, "ERROR RANGO") == 0);
    (void)protocolo_ejecutar("OBTENER ESTADISTICAS", &configuracion, estadisticas, sensores,
                            guardar_bien, &guardada, salida, sizeof salida);
    VERIFICAR(strcmp(salida, "ESTADISTICAS ACIERTOS=1 ERRORES=2 PORCIONES=3 RECHAZADAS=4") == 0);
    (void)protocolo_ejecutar("OBTENER SENSORES", &configuracion, estadisticas, sensores,
                            guardar_bien, &guardada, salida, sizeof salida);
    VERIFICAR(strcmp(salida, "SENSORES NIVEL=75 HUMEDAD=20 ESTADO=BUENO") == 0);
    sensores.humedad_pct = 61u;
    sensores.buen_estado = false;
    (void)protocolo_ejecutar("OBTENER SENSORES", &configuracion, estadisticas, sensores,
                            guardar_bien, &guardada, salida, sizeof salida);
    VERIFICAR(strcmp(salida, "SENSORES NIVEL=75 HUMEDAD=61 ESTADO=HUMEDO") == 0);
    (void)protocolo_ejecutar("GUARDAR", &configuracion, estadisticas, sensores,
                            guardar_bien, &guardada, salida, sizeof salida);
    VERIFICAR(guardada && strcmp(salida, "BIEN") == 0);
    return 0;
}

int main(void)
{
    VERIFICAR(probar_dispensador() == 0);
    VERIFICAR(probar_sensores() == 0);
    VERIFICAR(probar_monitor_humedad() == 0);
    VERIFICAR(probar_juego() == 0);
    VERIFICAR(probar_filtro_boton_activo_bajo() == 0);
    VERIFICAR(probar_indicador_juego() == 0);
    VERIFICAR(probar_configuracion_y_protocolo() == 0);
    puts("todas las pruebas de dominio del firmware pasaron");
    return 0;
}
