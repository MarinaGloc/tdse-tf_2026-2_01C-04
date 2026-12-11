/* app.c
- Coordinador principal de la aplicacion del dispensador de mascotas.
- Integra lectura no bloqueante de sensores ADC, filtrado de botones, logica del juego, control del dispensador y comandos Bluetooth.
*/

#include "app.h"
#include "comunicacion_bluetooth.h"
#include "configuracion_flash.h"
#include "depuracion_humedad.h"
#include "dispensador.h"
#include "dwt.h"
#include "filtro_boton.h"
#include "indicador_juego.h"
#include "juego.h"
#include "monitor_humedad.h"
#include "protocolo.h"
#include "sensores.h"

#define INTERVALO_DESAFIO_MS 3000u
#define INTERVALO_SENSORES_MS 250u
#define FEEDBACK_PREMIO_MS 500u
#define FEEDBACK_ERROR_MS 500u
#define CANAL_ROJO 0u
#define CANAL_VERDE 1u
#define TASK_X_NOE_INI 0ul
#define TASK_X_LET_INI 0ul
#define TASK_X_BCET_INI UINT32_MAX
#define TASK_X_WCET_INI 0ul

typedef struct {
    uint32_t NOE;
    uint32_t LET;
    uint32_t BCET;
    uint32_t WCET;
} task_dta_t;

enum {
    TASK_LED = 0,
    TASK_SENSORS,
    TASK_SERVO,
    TASK_FSM_MAIN,
    TASK_BLUETOOTH,
    TASK_QTY
};

uint32_t g_app_cnt;
uint32_t g_app_runtime_us;
task_dta_t task_dta_list[TASK_QTY];
const char *task_name_list[TASK_QTY] = {
    "led_update", "sensors_update", "servo_update", "fsm_main_update", "Bluetooth"
};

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
static indicador_juego_t indicador;
static monitor_humedad_t monitor_humedad;
static const uint16_t pines_botones[JUEGO_CANTIDAD_CANALES] = {
    JUEGO_BOTON_1_Pin, JUEGO_BOTON_2_Pin, JUEGO_BOTON_3_Pin
};
static const uint16_t pines_led[JUEGO_CANTIDAD_CANALES] = {
    JUEGO_RGB_ROJO_Pin, JUEGO_RGB_VERDE_Pin, JUEGO_RGB_AZUL_Pin
};

static uint8_t canal_visible_juego(uint32_t ahora_ms)
{
    uint8_t canal = indicador_juego_canal(&indicador, ahora_ms);
    return canal != JUEGO_SIN_BOTON ? canal : juego_canal_presentado(&juego, ahora_ms);
}

static bool guardar_configuracion(const configuracion_t *valor, void *contexto)
{
    (void)contexto;
    return configuracion_flash_guardar(valor);
}

static void led_update(uint32_t ahora_ms)
{
    uint8_t canal_visible = canal_visible_juego(ahora_ms);
    uint8_t i;

    for (i = 0u; i < JUEGO_CANTIDAD_CANALES; i++) {
        GPIO_PinState encendido = canal_visible == i ? GPIO_PIN_SET : GPIO_PIN_RESET;
        HAL_GPIO_WritePin(GPIOC, pines_led[i], encendido);
    }
}

static void servo_update(uint32_t ahora_ms)
{
    estado_dispensador_t estado;
    bool boton_usuario;

    boton_usuario = HAL_GPIO_ReadPin(B1_GPIO_Port, B1_Pin) == GPIO_PIN_RESET;
    if (filtro_boton_actualizar(&filtro_boton_usuario, boton_usuario, ahora_ms))
        (void)app_solicitar_programada(ahora_ms);
    dispensador_actualizar(&dispensador, ahora_ms);
    estado = dispensador_estado(&dispensador);
    HAL_GPIO_WritePin(RGB_VERDE_GPIO_Port, RGB_VERDE_Pin,
                      estado == DISPENSADOR_DISPONIBLE ? GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_GPIO_WritePin(RGB_AZUL_GPIO_Port, RGB_AZUL_Pin, GPIO_PIN_RESET);
    TIM3->CCR3 = estado == DISPENSADOR_ENTREGANDO ? (ahora_ms % 1000u) :
                 (estado == DISPENSADOR_BLOQUEADO ? 999u : 0u);
}

static void Bluetooth(void)
{
    char comando[80];
    char respuesta[120];
    if (comunicacion_bluetooth_leer_linea(comando, sizeof comando)) {
        estadisticas_protocolo_t estadisticas = {
            juego_aciertos(&juego), juego_errores(&juego),
            dispensador_entregadas(&dispensador), dispensador_rechazadas(&dispensador)
        };
        sensores_protocolo_t sensores = {
            app_nivel_porcentaje(), app_humedad_porcentaje(),
            app_alimento_en_buen_estado()
        };
        (void)protocolo_ejecutar(comando, &configuracion, estadisticas, sensores,
                                guardar_configuracion, 0, respuesta, sizeof respuesta);
        juego_establecer_tiempo(&juego, configuracion.tiempo_respuesta_ms);
        dispensador_establecer_limite(&dispensador, configuracion.limite_premios);
        (void)comunicacion_bluetooth_enviar_linea(respuesta);
    }
}

static void sensors_update(uint32_t ahora_ms)
{
    if (adc_pendiente) {
        if ((ADC1->SR & ADC_SR_EOC) != 0u) {
            uint16_t valor = (uint16_t)ADC1->DR;
            if (canal_adc == 0u) {
                lecturas.nivel_crudo = valor;
            } else {
                uint8_t humedad_pct;
                bool estado_bueno;
                lecturas.humedad_cruda = valor;
                humedad_pct = app_humedad_porcentaje();
                estado_bueno = sensores_alimento_en_buen_estado(humedad_pct);
                dispensador_establecer_humedad_segura(&dispensador, estado_bueno);
                if (monitor_humedad_necesita_informe(&monitor_humedad, estado_bueno)) {
                    depuracion_humedad_solicitar(humedad_pct, estado_bueno);
                    monitor_humedad_confirmar_informe(&monitor_humedad, estado_bueno);
                }
            }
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

static void fsm_main_update(uint32_t ahora_ms)
{
    uint8_t secuencia[JUEGO_MAXIMO_SECUENCIA];
    uint8_t presionado = JUEGO_SIN_BOTON;
    uint8_t i;
    resultado_juego_t resultado;

    for (i = 0u; i < JUEGO_CANTIDAD_CANALES; i++) {
        bool crudo = HAL_GPIO_ReadPin(GPIOC, pines_botones[i]) == GPIO_PIN_RESET;
        if (filtro_boton_actualizar(&filtros_botones[i], crudo, ahora_ms)) presionado = i;
    }
    if (!juego_activo(&juego) &&
        ((uint32_t)(ahora_ms - ultimo_desafio_ms) >= INTERVALO_DESAFIO_MS)) {
        for (i = 0u; i < configuracion.dificultad; i++)
            secuencia[i] = (uint8_t)(((ahora_ms >> (i * 3u)) + (uint32_t)(i * 5u)) % 3u);
        (void)juego_iniciar_secuencia(&juego, secuencia, configuracion.dificultad, ahora_ms);
    }
    resultado = juego_actualizar(&juego, presionado, ahora_ms);
    if (resultado == JUEGO_BOTON_CORRECTO) {
        indicador_juego_iniciar(&indicador, presionado, JUEGO_SIN_BOTON, 0u, ahora_ms);
    } else if (resultado == JUEGO_PREMIO) {
        indicador_juego_iniciar(&indicador, presionado, CANAL_VERDE, FEEDBACK_PREMIO_MS, ahora_ms);
        ultimo_desafio_ms = ahora_ms;
        (void)dispensador_solicitar(&dispensador, ahora_ms);
    } else if (resultado == JUEGO_ERROR) {
        indicador_juego_iniciar(&indicador, presionado, CANAL_ROJO, FEEDBACK_ERROR_MS, ahora_ms);
        ultimo_desafio_ms = ahora_ms;
    } else if (resultado == JUEGO_TIEMPO_AGOTADO) {
        indicador_juego_iniciar(&indicador, JUEGO_SIN_BOTON, CANAL_ROJO, FEEDBACK_ERROR_MS, ahora_ms);
        ultimo_desafio_ms = ahora_ms;
    }
}

static void task_dta_update(uint32_t index)
{
    task_dta_t *data = &task_dta_list[index];

    data->NOE++;
    data->LET = cycle_counter_get_time_us();
    if (data->BCET > data->LET) data->BCET = data->LET;
    if (data->WCET < data->LET) data->WCET = data->LET;
    g_app_runtime_us += data->LET;
}

void app_inicializar(void)
{
    uint32_t ahora_ms = HAL_GetTick();
    uint32_t index;
    uint8_t i;
    if (!configuracion_flash_cargar(&configuracion)) configuracion_predeterminada(&configuracion);
    (void)juego_inicializar(&juego, (configuracion_juego_t){configuracion.tiempo_respuesta_ms});
    (void)dispensador_inicializar(&dispensador,
        (configuracion_dispensador_t){configuracion.limite_premios, 3600000u, 1000u}, ahora_ms);
    dispensador_establecer_humedad_segura(&dispensador, false);
    for (i=0u; i<JUEGO_CANTIDAD_CANALES; i++) {
        filtro_boton_inicializar(&filtros_botones[i],
            HAL_GPIO_ReadPin(GPIOC, pines_botones[i]) == GPIO_PIN_RESET, ahora_ms);
    }
    filtro_boton_inicializar(&filtro_boton_usuario,
        HAL_GPIO_ReadPin(B1_GPIO_Port, B1_Pin) == GPIO_PIN_RESET, ahora_ms);
    g_app_cnt = 0u;
    g_app_runtime_us = 0u;
    cycle_counter_init();
    for (index = 0u; index < TASK_QTY; index++) {
        task_dta_list[index].NOE = TASK_X_NOE_INI;
        task_dta_list[index].LET = TASK_X_LET_INI;
        task_dta_list[index].BCET = TASK_X_BCET_INI;
        task_dta_list[index].WCET = TASK_X_WCET_INI;
    }
}

void app_actualizar(uint32_t ahora_ms)
{
    g_app_cnt++;
    g_app_runtime_us = 0u;

    cycle_counter_reset();
    Bluetooth();
    task_dta_update(TASK_BLUETOOTH);

    depuracion_humedad_actualizar();

    cycle_counter_reset();
    sensors_update(ahora_ms);
    task_dta_update(TASK_SENSORS);

    cycle_counter_reset();
    fsm_main_update(ahora_ms);
    task_dta_update(TASK_FSM_MAIN);

    cycle_counter_reset();
    servo_update(ahora_ms);
    task_dta_update(TASK_SERVO);

    cycle_counter_reset();
    led_update(ahora_ms);
    task_dta_update(TASK_LED);
}

bool app_solicitar_programada(uint32_t ahora_ms) { return dispensador_solicitar(&dispensador, ahora_ms); }
uint32_t app_aciertos(void) { return juego_aciertos(&juego); }
uint32_t app_errores(void) { return juego_errores(&juego); }
uint32_t app_porciones(void) { return dispensador_entregadas(&dispensador); }
uint32_t app_rechazadas(void) { return dispensador_rechazadas(&dispensador); }
uint16_t app_nivel_crudo(void) { return lecturas.nivel_crudo; }
uint16_t app_humedad_cruda(void) { return lecturas.humedad_cruda; }
uint8_t app_nivel_porcentaje(void) { return sensor_porcentaje(lecturas.nivel_crudo, (calibracion_sensor_t){500u, 3500u}); }
uint8_t app_humedad_porcentaje(void) { return sensor_porcentaje(lecturas.humedad_cruda, (calibracion_sensor_t){3500u, 500u}); }
bool app_alimento_en_buen_estado(void) { return sensores_alimento_en_buen_estado(app_humedad_porcentaje()); }
