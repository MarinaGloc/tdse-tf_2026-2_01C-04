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

void sensores_establecer_crudos(lecturas_sensores_t *lecturas, uint16_t nivel_crudo, uint16_t humedad_cruda)
{
    lecturas->nivel_crudo = nivel_crudo;
    lecturas->humedad_cruda = humedad_cruda;
}

bool sensores_alimento_en_buen_estado(uint8_t humedad_pct)
{
    return humedad_pct <= HUMEDAD_MAXIMA_SEGURA_PCT;
}
