#include "aplicacion.h"
#include "comunicacion_bluetooth.h"
#include "configuracion_flash.h"
#include "dispensador.h"
#include "filtro_boton.h"
#include "juego.h"
#include "protocolo.h"
#include "sensores.h"

#define INTERVALO_DESAFIO_MS 2000u
#define INTERVALO_SENSORES_MS 250u

static juego_t juego;
static dispensador_t dispensador;
static lecturas_sensores_t lecturas;
static configuracion_t configuracion;
static uint32_t ultimo_desafio_ms;
static uint32_t ultimo_sensor_ms;
static filtro_boton_t filtros_botones[JUEGO_CANTIDAD_CANALES];
static filtro_boton_t filtro_boton_usuario;
static bool adc_pendiente;
static uint8_t canal_adc;
static uint32_t inicio_adc_ms;
static const uint16_t pines_botones[JUEGO_CANTIDAD_CANALES] = {
    JUEGO_BOTON_1_Pin, JUEGO_BOTON_2_Pin, JUEGO_BOTON_3_Pin, JUEGO_BOTON_4_Pin
};
static const uint16_t pines_led[JUEGO_CANTIDAD_CANALES] = {
    JUEGO_LED_1_Pin, JUEGO_LED_2_Pin, JUEGO_LED_3_Pin, JUEGO_LED_4_Pin
};

static bool guardar_configuracion(const configuracion_t *valor, void *contexto)
{
    (void)contexto;
    return configuracion_flash_guardar(valor);
}

static void actualizar_bluetooth(void)
{
    char comando[80];
    char respuesta[120];
    if (comunicacion_bluetooth_leer_linea(comando, sizeof comando)) {
        estadisticas_protocolo_t estadisticas = {
            juego_aciertos(&juego), juego_errores(&juego),
            dispensador_entregadas(&dispensador), dispensador_rechazadas(&dispensador)
        };
        sensores_protocolo_t sensores = {
            aplicacion_nivel_porcentaje(), aplicacion_humedad_porcentaje(),
            aplicacion_alimento_en_buen_estado()
        };
        (void)protocolo_ejecutar(comando, &configuracion, estadisticas, sensores,
                                guardar_configuracion, 0, respuesta, sizeof respuesta);
        juego_establecer_tiempo(&juego, configuracion.tiempo_respuesta_ms);
        dispensador_establecer_limite(&dispensador, configuracion.limite_premios);
        (void)comunicacion_bluetooth_enviar_linea(respuesta);
    }
}

static void actualizar_adc(uint32_t ahora_ms)
{
    if (adc_pendiente) {
        if ((ADC1->SR & ADC_SR_EOC) != 0u) {
            uint16_t valor = (uint16_t)ADC1->DR;
            if (canal_adc == 0u) lecturas.nivel_crudo = valor;
            else lecturas.humedad_cruda = valor;
            canal_adc ^= 1u;
            adc_pendiente = false;
            ultimo_sensor_ms = ahora_ms;
        } else if ((uint32_t)(ahora_ms - inicio_adc_ms) >= 5u) {
            adc_pendiente = false;
        }
        return;
    }
    if ((uint32_t)(ahora_ms - ultimo_sensor_ms) < INTERVALO_SENSORES_MS) return;
    ADC1->SQR3 = canal_adc;
    ADC1->CR2 |= ADC_CR2_ADON | ADC_CR2_SWSTART;
    inicio_adc_ms = ahora_ms;
    adc_pendiente = true;
}

void aplicacion_inicializar(void)
{
    uint32_t ahora_ms = HAL_GetTick();
    uint8_t i;
    if (!configuracion_flash_cargar(&configuracion)) configuracion_predeterminada(&configuracion);
    (void)juego_inicializar(&juego, (configuracion_juego_t){configuracion.tiempo_respuesta_ms});
    (void)dispensador_inicializar(&dispensador,
        (configuracion_dispensador_t){configuracion.limite_premios, 3600000u, 1000u}, ahora_ms);
    for (i=0u; i<JUEGO_CANTIDAD_CANALES; i++) {
        filtro_boton_inicializar(&filtros_botones[i],
            HAL_GPIO_ReadPin(GPIOC, pines_botones[i]) == GPIO_PIN_RESET, ahora_ms);
    }
    filtro_boton_inicializar(&filtro_boton_usuario,
        HAL_GPIO_ReadPin(B1_GPIO_Port, B1_Pin) == GPIO_PIN_RESET, ahora_ms);
}

void aplicacion_actualizar(uint32_t ahora_ms)
{
    uint8_t secuencia[JUEGO_MAXIMO_SECUENCIA];
    uint8_t presionado = JUEGO_SIN_BOTON;
    uint8_t i;
    bool boton_usuario;
    estado_dispensador_t estado;

    actualizar_bluetooth();
    for (i=0u; i<JUEGO_CANTIDAD_CANALES; i++) {
        bool crudo = HAL_GPIO_ReadPin(GPIOC, pines_botones[i]) == GPIO_PIN_RESET;
        if (filtro_boton_actualizar(&filtros_botones[i], crudo, ahora_ms)) presionado = i;
    }
    if (!juego_activo(&juego) && ((uint32_t)(ahora_ms - ultimo_desafio_ms) >= INTERVALO_DESAFIO_MS)) {
        for (i=0u; i<configuracion.dificultad; i++)
            secuencia[i] = (uint8_t)(((ahora_ms >> (i*3u)) + (uint32_t)(i*5u)) % 3u);
        (void)juego_iniciar_secuencia(&juego, secuencia, configuracion.dificultad, ahora_ms);
        ultimo_desafio_ms = ahora_ms;
    }
    if (juego_actualizar(&juego, presionado, ahora_ms) == JUEGO_PREMIO)
        (void)dispensador_solicitar(&dispensador, ahora_ms);

    boton_usuario = HAL_GPIO_ReadPin(B1_GPIO_Port, B1_Pin) == GPIO_PIN_RESET;
    if (filtro_boton_actualizar(&filtro_boton_usuario, boton_usuario, ahora_ms))
        (void)aplicacion_solicitar_programada(ahora_ms);
    dispensador_actualizar(&dispensador, ahora_ms);

    for (i=0u; i<JUEGO_CANTIDAD_CANALES; i++) {
        GPIO_PinState encendido = juego_canal_presentado(&juego, ahora_ms) == i ? GPIO_PIN_SET : GPIO_PIN_RESET;
        HAL_GPIO_WritePin(GPIOC, pines_led[i], encendido);
    }

    estado = dispensador_estado(&dispensador);
    HAL_GPIO_WritePin(RGB_VERDE_GPIO_Port, RGB_VERDE_Pin,
                      estado == DISPENSADOR_DISPONIBLE ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(RGB_AZUL_GPIO_Port, RGB_AZUL_Pin, GPIO_PIN_RESET);
    TIM3->CCR3 = estado == DISPENSADOR_ENTREGANDO ? (ahora_ms % 1000u) :
                 (estado == DISPENSADOR_BLOQUEADO ? 999u : 0u);
    actualizar_adc(ahora_ms);
}

bool aplicacion_solicitar_programada(uint32_t ahora_ms) { return dispensador_solicitar(&dispensador, ahora_ms); }
uint32_t aplicacion_aciertos(void) { return juego_aciertos(&juego); }
uint32_t aplicacion_errores(void) { return juego_errores(&juego); }
uint32_t aplicacion_porciones(void) { return dispensador_entregadas(&dispensador); }
uint32_t aplicacion_rechazadas(void) { return dispensador_rechazadas(&dispensador); }
uint16_t aplicacion_nivel_crudo(void) { return lecturas.nivel_crudo; }
uint16_t aplicacion_humedad_cruda(void) { return lecturas.humedad_cruda; }
uint8_t aplicacion_nivel_porcentaje(void) { return sensor_porcentaje(lecturas.nivel_crudo, (calibracion_sensor_t){500u, 3500u}); }
uint8_t aplicacion_humedad_porcentaje(void) { return sensor_porcentaje(lecturas.humedad_cruda, (calibracion_sensor_t){3500u, 500u}); }
bool aplicacion_alimento_en_buen_estado(void) { return sensores_alimento_en_buen_estado(aplicacion_humedad_porcentaje()); }
