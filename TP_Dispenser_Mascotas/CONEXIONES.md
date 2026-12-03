# Conexiones del prototipo

Todas las masas (`GND`) deben estar unidas. Las entradas del STM32F103RB admiten como máximo **3,3 V**: no conecte una salida analógica de 5 V directamente a PA0 o PA1.

## Juego de cuatro canales

| Canal | Pulsador | LED |
|---|---|---|
| 1 | PC0 | PC4 |
| 2 | PC1 | PC5 |
| 3 | PC2 | PC6 |
| 4 | PC3 | PC7 |

- Cada pulsador se conecta entre su pin PC0–PC3 y GND. El firmware activa el pull-up interno; no hace falta una resistencia externa.
- Cada LED individual se conecta: pin PC4–PC7 → resistencia de 220–330 Ω → ánodo del LED; cátodo → GND.

## LED RGB que simula el servomotor

La configuración inicial supone un módulo **común cátodo**:

| Canal RGB | Pin STM32 |
|---|---|
| Rojo (PWM) | PB0 / TIM3_CH3 |
| Verde | PB1 |
| Azul | PB10 |
| Cátodo común | GND |

Si el módulo no incorpora resistencias, colocar una resistencia de 220–330 Ω en serie con cada canal. Verde fijo indica disponibilidad, rojo animado indica una entrega y rojo fijo indica que se alcanzó el límite. El canal azul queda reservado.

Si el módulo es común ánodo, su común va a 3,3 V y se debe invertir la polaridad de las tres salidas en `Core/Src/app.c`.

## Sensores analógicos

| Señal | Pin STM32 |
|---|---|
| Nivel de alimento (AO) | PA0 / ADC1_IN0 |
| Humedad (AO) | PA1 / ADC1_IN1 |
| Alimentación | 3,3 V |
| Masa | GND común |

Usar la salida analógica `AO`, no la salida digital `DO`. Si un módulo sólo funciona a 5 V, comprobar con multímetro su tensión de salida y añadir un divisor resistivo para que nunca supere 3,3 V.

Los valores iniciales de calibración están en `Core/Src/app.c`: nivel 500–3500 cuentas y humedad 3500–500 cuentas. Deben ajustarse midiendo cada sensor en sus condiciones seca/vacía y húmeda/llena.

## Prueba rápida

1. Encender la placa; cada dos segundos se inicia automáticamente un desafío y parpadea uno de los cuatro LEDs.
2. Presionar el botón correspondiente antes de 30 segundos. Una respuesta correcta inicia durante un segundo la animación roja del RGB.
3. Presionar B1 para simular una entrega programada.
4. Después de cinco entregas dentro de una hora, el RGB queda rojo fijo y las solicitudes siguientes se rechazan.
5. Variar cada entrada analógica entre GND y 3,3 V para comprobar lecturas entre 0 y 4095 antes de conectar sensores reales.

