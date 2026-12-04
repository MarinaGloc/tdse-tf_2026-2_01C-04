#include "sensores.h"

#define PERIODO_LECTURA_MS   1000
#define ADC_MAX_VALOR        4095
#define HUMEDAD_MAX_SEGURA   60

ADC_HandleTypeDef *sensor_hadc = NULL;
uint32_t lectura_cnt_ms = 0;


uint8_t nivel_alimento_pct = 0;
uint8_t humedad_alimento_pct = 0;
bool alimento_buen_estado = true;


uint16_t leer_canal_adc(uint32_t canal){


    ADC_ChannelConfTypeDef sConfig;
    sConfig.Channel = canal;
    sConfig.Rank = 1;
    sConfig.SamplingTime = ADC_SAMPLETIME_71CYCLES_5;


    HAL_ADC_ConfigChannel(sensor_hadc, &sConfig);
    HAL_ADC_Start(sensor_hadc);
    HAL_ADC_PollForConversion(sensor_hadc, 10);

    uint16_t aux_ADC = (uint16_t)HAL_ADC_GetValue(sensor_hadc);
    HAL_ADC_Stop(sensor_hadc);

    return aux_ADC;
}

void sensores_init(ADC_HandleTypeDef *hadc){


    sensor_hadc = hadc;
    lectura_cnt_ms = 0;

}

void sensores_update(void){
    lectura_cnt_ms++;

    if (lectura_cnt_ms >= PERIODO_LECTURA_MS){
        lectura_cnt_ms = 0;

        uint16_t aux_nivel = leer_canal_adc(ADC_CHANNEL_0);
        nivel_alimento_pct = (uint8_t)((aux_nivel * 100) / ADC_MAX_VALOR);

        uint16_t aux_humedad = leer_canal_adc(ADC_CHANNEL_1);
        humedad_alimento_pct = (uint8_t)((aux_humedad * 100) / ADC_MAX_VALOR);

        if (humedad_alimento_pct <= HUMEDAD_MAX_SEGURA)
             alimento_buen_estado = true;

        else
             alimento_buen_estado = false;

    }
}

uint8_t sensores_nivel_comida(void){

    return nivel_alimento_pct;

}

uint8_t sensores_humedad(void){

    return humedad_alimento_pct;

}

bool sensores_alimento_en_buen_estado(void){

    return alimento_buen_estado;

}
