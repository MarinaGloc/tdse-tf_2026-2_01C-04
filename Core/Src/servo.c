#include "servo.h"

#define PWM_CERRADO      1000
#define PWM_ABIERTO       2000
#define TIEMPO_APERTURA_MS   1000


#define MAX_PREMIOS_VENTANA  3
#define VENTANA_TIEMPO_MS    60000

typedef enum {
    SERVO_REPOSO = 0,
    SERVO_ABIERTO
} servo_state_t;


TIM_HandleTypeDef *servo_htim = NULL;
uint32_t servo_channel = 0;

servo_state_t estado_servo = SERVO_REPOSO;
uint32_t apertura_cnt_ms = 0;


uint8_t premios_en_ventana = 0;
uint32_t ventana_cnt_ms = 0;



void servo_init(TIM_HandleTypeDef *htim, uint32_t channel){


	servo_htim = htim;
    servo_channel = channel;

    estado_servo = SERVO_REPOSO;
    premios_en_ventana = 0;
    ventana_cnt_ms = 0;


    __HAL_TIM_SET_COMPARE(servo_htim, servo_channel, PWM_CERRADO);
    HAL_TIM_PWM_Start(servo_htim, servo_channel);

}

bool servo_dispensar(void){

	bool aux;
    if (estado_servo != SERVO_REPOSO || premios_en_ventana >= MAX_PREMIOS_VENTANA)

        aux = false;


    premios_en_ventana++;
    apertura_cnt_ms = TIEMPO_APERTURA_MS;
    __HAL_TIM_SET_COMPARE(servo_htim, servo_channel, PWM_ABIERTO);
    estado_servo = SERVO_ABIERTO;

    aux = true;
    return aux;


}

void servo_update(void){

    if (estado_servo == SERVO_ABIERTO){

        if (apertura_cnt_ms > 0)
            apertura_cnt_ms--;

        else{

            __HAL_TIM_SET_COMPARE(servo_htim, servo_channel, PWM_CERRADO);
            estado_servo = SERVO_REPOSO;
        }
    }


    if (premios_en_ventana > 0){
        ventana_cnt_ms++;
        if (ventana_cnt_ms >= VENTANA_TIEMPO_MS){

            ventana_cnt_ms = 0;
            premios_en_ventana = 0;
        }
    }
}
