# Conexiones del prototipo

Todas las masas (`GND`) deben estar unidas. Las entradas del STM32F103RB admiten como máximo **3,3 V**: no conecte una salida analógica de 5 V directamente a PA0 o PA1.

## Juego secuencial con un módulo RGB

| Color mostrado | Pulsador correspondiente | Canal RGB |
|---|---|---|
| Rojo | PC0 | PC4 |
| Verde | PC1 | PC5 |
| Azul | PC2 | PC6 |

- Cada pulsador va entre PC0–PC2 y GND. El firmware activa el pull-up interno; no hace falta una resistencia externa.
- Para un módulo RGB de cátodo común: conectar el cátodo a GND y cada canal rojo, verde y azul a PC4, PC5 y PC6 respectivamente, con resistencias de 220–330 Ω si el módulo no las incorpora.
- La secuencia se presenta con colores: rojo corresponde al botón 1, verde al botón 2 y azul al botón 3.
- Cada color permanece encendido 1500 ms y hay 500 ms de pausa entre colores.
- Durante la etapa de respuesta, cada pulsación muestra durante 300 ms el color del botón detectado: rojo para PC0, verde para PC1 y azul para PC2. Los aciertos intermedios no agregan otro color; el siguiente botón se acepta al terminar esos 300 ms y desde allí comienza su tiempo límite. Solo al completar toda la secuencia se muestra verde durante 500 ms. Una respuesta incorrecta muestra primero el color pulsado y después rojo durante 500 ms. Si el tiempo se agota sin pulsar, se muestra directamente rojo durante 500 ms.

## LED RGB que simula el servomotor

La configuración inicial supone un módulo **común cátodo**:

| Canal RGB | Pin STM32 |
|---|---|
| Rojo (PWM) | PB0 / TIM3_CH3 |
| Verde | PB1 |
| Azul | PB10 |
| Cátodo común | GND |

Si el módulo no incorpora resistencias, colocar una resistencia de 220–330 Ω en serie con cada canal. Verde fijo indica disponibilidad, rojo animado indica una entrega y rojo fijo indica bloqueo por humedad, por falta de una primera lectura válida o por haber alcanzado el límite. El canal azul queda reservado.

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

### Mensajes de humedad en STM32CubeIDE

El firmware envía por SWV/ITM el primer estado medido por el HW-390 y luego informa solamente los cambios de estado:

```text
Humedad: 42% - Estado: BUENO
Humedad: 68% - Estado: HUMEDO
```

Para visualizar los mensajes:

1. Abrir `Run > Debug Configurations`, seleccionar la configuración del proyecto y entrar en `Debugger`.
2. Habilitar `Serial Wire Viewer (SWV)` y establecer `Core Clock` en `64 MHz`.
3. Iniciar la sesión de depuración.
4. Abrir `Window > Show View > SWV > SWV ITM Data Console`.
5. En la configuración de esa vista habilitar `ITM Port 0`.
6. Presionar el botón rojo `Start/Stop Trace` de la vista y luego reanudar el programa.

La salida SWV no utiliza USART2 y por lo tanto no interfiere con el HM-10. El umbral actual considera `BUENO` hasta 60 % inclusive y `HUMEDO` por encima de 60 %.

### Bloqueo del dispensador por humedad

- Al encender, el dispensador permanece bloqueado hasta obtener la primera lectura del HW-390.
- Con estado `HUMEDO`, se rechazan tanto los premios del juego como las entregas solicitadas con el botón azul de la Nucleo.
- Cada intento bloqueado incrementa la estadística de porciones rechazadas.
- El RGB del dispensador permanece rojo mientras el alimento esté húmedo.
- Cuando el estado vuelve a `BUENO`, el dispensador se desbloquea automáticamente, salvo que también se haya alcanzado el límite de premios de la ventana actual.

## Bluetooth HM-10

| HM-10 | STM32 Nucleo-F103RB |
|---|---|
| VCC | 3,3 V |
| GND | GND común |
| TXD | PA3 / USART2_RX |
| RXD | PA2 / USART2_TX |

TX y RX se conectan cruzados. El firmware usa **9600 baud, 8 bits, sin paridad y 1 bit de parada**. No conectar señales UART de 5 V al STM32. La Flash usada para la configuración es interna: el módulo de memoria I2C/SPI no se conecta.

Comandos terminados en salto de línea: `OBTENER CONFIGURACION`, `ESTABLECER TIEMPO 30000`, `ESTABLECER DIFICULTAD 2`, `ESTABLECER LIMITE 5`, `GUARDAR`, `OBTENER ESTADISTICAS` y `OBTENER SENSORES`.

## Funcionamiento del juego

La dificultad define la longitud de la secuencia: uno, dos o tres colores. Cada color permanece encendido 1500 ms y hay 500 ms entre pasos. Después se deben presionar los botones en el mismo orden. El tiempo límite vuelve a empezar después de cada botón correcto. El siguiente desafío comienza tres segundos después de finalizar el anterior.

## Prueba rápida

1. Encender la placa; tres segundos después se inicia automáticamente una secuencia de colores. Los desafíos siguientes comienzan tres segundos después de terminar el anterior.
2. Presionar los botones en el orden mostrado. Una respuesta correcta completa inicia durante un segundo la animación roja del RGB.
3. Presionar B1 para simular una entrega programada.
4. Después de cinco entregas dentro de una hora, el RGB queda rojo fijo y las solicitudes siguientes se rechazan.
5. Variar cada entrada analógica entre GND y 3,3 V para comprobar lecturas entre 0 y 4095 antes de conectar sensores reales.
6. En Android, buscar el HM-10, conectar, leer la configuración y actualizar las estadísticas.

