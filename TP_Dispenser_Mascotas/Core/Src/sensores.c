/* sensores.c
- Procesamiento de lecturas analogicas de los sensores de nivel y humedad del alimento.
- Convierte valores crudos del ADC a porcentajes segun calibracion y evalua si la humedad es segura.
*/

#include "sensores.h"

uint8_t sensor_porcentaje(uint16_t valor_crudo, calibracion_sensor_t calibracion)
{
    if (calibracion.seco == calibracion.humedo) return 0u;
    if (calibracion.seco < calibracion.humedo) {
        if (valor_crudo <= calibracion.seco) return 0u;
        if (valor_crudo >= calibracion.humedo) return 100u;
        return (uint8_t)(((uint32_t)(valor_crudo - calibracion.seco) * 100u) /
                         (uint32_t)(calibracion.humedo - calibracion.seco));
    }
    if (valor_crudo >= calibracion.seco) return 0u;
    if (valor_crudo <= calibracion.humedo) return 100u;
    return (uint8_t)(((uint32_t)(calibracion.seco - valor_crudo) * 100u) /
                     (uint32_t)(calibracion.seco - calibracion.humedo));
}

void sensores_establecer_adc(lecturas_sensores_t *lecturas, uint16_t nivel_adc, uint16_t humedad_adc)
{
    lecturas->nivel_adc = nivel_adc;
    lecturas->humedad_adc = humedad_adc;
}

bool sensores_alimento_en_buen_estado(uint8_t humedad_pct)
{
    return humedad_pct <= HUMEDAD_MAXIMA_SEGURA_PCT;
}
