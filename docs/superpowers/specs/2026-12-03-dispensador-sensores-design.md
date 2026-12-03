# Diseño de interacción, dispensador simulado y sensores

## Intención

Completar en `TP_Dispenser_Mascotas` la interacción del juego, la lógica de entrega y límite de premios, y el sensado analógico. El servomotor se reemplaza por un módulo LED RGB para poder demostrar el comportamiento sin hardware mecánico.

## Alcance

- Cuatro canales de juego, cada uno con un LED y un pulsador con antirrebote.
- Desafío con selección de canal, parpadeo, tiempo límite configurable y registro de aciertos/errores.
- Una respuesta correcta solicita una porción al dispensador.
- Entrada separada para solicitar una porción programada; mientras la app no forme parte de este incremento, se podrá activar desde el pulsador integrado B1 y desde una API del firmware.
- Límite configurable de porciones dentro de una ventana temporal.
- LED RGB como simulador: PWM durante una entrega, verde en reposo disponible y rojo cuando el límite bloquea una entrega.
- Dos entradas ADC para nivel y humedad, con lectura cruda y porcentaje normalizado mediante umbrales configurables.

## Fuera de alcance

- Buzzer, tono de estímulo y tonos de acierto/error (requisitos 1.2 y 1.5).
- Aplicación móvil, Bluetooth y persistencia Flash del alcance anterior.
- Accionamiento de un servomotor real.
- Calibración definitiva de sensores físicos aún no seleccionados.

## Asignación propuesta de pines

| Función | Pin |
|---|---|
| Sensores analógicos de nivel y humedad | PA0 / PA1 (ADC1) |
| USART2 existente | PA2 / PA3 |
| LED integrado de diagnóstico | PA5 |
| Pulsadores de juego 1–4 | PC0 / PC1 / PC2 / PC3 |
| LEDs de juego 1–4 | PC4 / PC5 / PC6 / PC7 |
| RGB rojo con PWM | PB0 (TIM3_CH3) |
| RGB verde / azul | PB1 / PB10 |
| Solicitud programada simulada | PC13 (B1 integrado) |

El RGB se tratará inicialmente como común cátodo. La polaridad quedará centralizada para poder adaptarla fácilmente si el módulo resulta ser común ánodo.

## Enfoques considerados

1. Colores digitales solamente: simple, pero no demuestra PWM.
2. Un único canal PWM como sustituto directo del servo: representa el accionamiento, pero comunica mal los estados.
3. Enfoque combinado elegido: animación PWM durante la entrega y colores fijos para los estados disponible/bloqueado.

## Estructura

- `game`: máquina de estados del desafío, botones, LEDs y estadísticas.
- `dispenser`: ventana y límite de premios, solicitudes por acierto o programación, y estado del RGB.
- `sensors`: adquisición y normalización de las dos entradas ADC.
- `main.c`: inicialización generada por STM32Cube y ejecución periódica, sin concentrar reglas de negocio.
- Pruebas host para las reglas puras del juego, límite y normalización; compilación cruzada para verificar la integración HAL.

## Comportamiento y errores

- Los pulsadores serán activos en nivel bajo con pull-up.
- El juego no iniciará otro desafío mientras haya uno activo.
- Un botón incorrecto o el vencimiento incrementará errores; un botón correcto incrementará aciertos y solicitará una porción.
- El dispensador rechazará solicitudes al alcanzar el límite de la ventana, mantendrá el RGB rojo y contará el rechazo sin incrementar porciones entregadas.
- Las lecturas ADC se saturarán entre 0 y 100 %. Los umbrales iniciales serán constantes reemplazables después de calibrar los sensores.
- El firmware será no bloqueante: no se usarán demoras para antirrebote, parpadeo, entrega ni ventana temporal.

## Criterios de aceptación

- Los cuatro canales pueden iniciar y resolver desafíos con tiempo límite.
- Aciertos, errores, entregas y rechazos pueden consultarse desde APIs.
- Una respuesta correcta y B1 disparan la misma lógica de entrega.
- El límite impide entregas adicionales hasta que venza la ventana.
- El RGB muestra los tres estados definidos y usa PWM durante la entrega.
- Ambas entradas ADC producen valores crudos y porcentajes acotados.
- Las pruebas host y la compilación del firmware terminan correctamente.
