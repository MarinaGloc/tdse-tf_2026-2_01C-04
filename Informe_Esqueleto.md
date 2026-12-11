## Propuesta de Trabajo Final: Dispensador interactivo de premios para mascotas

**Autores:** Marina Gloc, Franco Schapira  
**Padrones:** 111698, 103462  
**Fecha:** 2do cuatrimestre 2026

---

## 0.1 Objetivo del Trabajo

Se busca como objetivo el diseño e implementación de un sistema embebido dispensador automático de alimento para mascotas capaz de dosificar las porciones de una manera segura, controlada y autónoma. La idea central consiste en regular la entrega de alimento mediante ventanas de tiempo y límites máximos de porciones para evitar así una sobrealimentación del animal. A su vez, se incorporan sensores para verificar tanto la disponibilidad de alimento dentro del dispenser como el nivel de humedad que presentan dichos alimentos.

El sistema gestiona la apertura y cierre de una compuerta accionada por servomotor mediante PWM, el monitoreo continuo por sensores y la señalización de estado mediante LEDs RGB. Dicho sistema opera bajo cuatro modos de operación diferentes:

- **Modo Normal (Alimentación programada):** El sistema supervisa continuamente el nivel de alimento, la humedad y el temporizador de ventana horaria. Ante una solicitud (programada por ventana temporal), el servomotor abre la compuerta durante un intervalo para liberar una porción y luego retorna a su posición de cierre.
- **Modo Entrenamiento (Desafío interactivo):** El sistema presenta una señal o secuencia visual en LEDs indicadores y aguarda la respuesta de la mascota sobre los botones pulsadores dentro de una ventana de tiempo de respuesta. Si el desafío se resuelve de manera satisfactoria, el servomotor libera una porción a modo de recompensa.
- **Bloqueo por ventana temporal (Control de cupo):** Una vez alcanzado el límite máximo de porciones configurado para la ventana de tiempo, el sistema prohíbe seguir alimentando a la mascota para proteger su dieta.
- **Condición crítica (Modo falla):** Si el sensor de nivel detecta bajo stock o si el sensor de humedad detecta alguna irregularidad, se suspende tanto la alimentación normal como el entrenamiento y se activan alertas visuales por medio de LEDs junto con un reporte de diagnóstico.

Se busca obtener como resultado un prototipo funcional que opere correctamente los cuatro modos de operación, implementando control de actuador por PWM, lectura de sensores analógicos por ADC, comunicación vía Bluetooth y una arquitectura *Bare Metal Event-Triggered* con un código no bloqueante.

---

## 0.2 Motivaciones

En la rutina diaria de muchos hogares, donde las personas pasan varias horas fuera por motivos tanto laborales como académicos, la alimentación manual de mascotas suele volverse un inconveniente provocando retrasos en los horarios de comida y una inexacta porción que puede generar una sobrealimentación.

En este contexto, un sistema embebido de dispensado y entrenamiento inteligente aporta soluciones concretas para problemáticas habituales:

- **Estimulación cognitiva mediante refuerzo positivo:** Integrar un modo de entrenamiento basado en una asociación estímulo-respuesta permite que la mascota aprenda a interactuar y reducir el sedentarismo; mientras está sola puede jugar y así aliviar el estrés generado por la soledad.
- **Prevención de la sobrealimentación:** Muchas mascotas sufren trastornos digestivos y sobrepeso debido a que sus dueños les miden la porción a "ojo". Incorporar límites de porciones por ventana temporal asegura una dosificación racional y saludable.
- **Preservación de la calidad y disponibilidad del alimento:** El alimento balanceado que se encuentra almacenado puede absorber humedad ambiente, lo que genera que pierda propiedades nutricionales, o bien agotarse sin que el dueño se dé cuenta. El monitoreo continuo permite anticipar la recarga o el mantenimiento y que la mascota pueda aprovechar completamente los nutrientes del alimento.
- **Evolución de la percepción visual (Teoría de Gladstone y visión tricromática):** En 1858 el escritor William Gladstone analizó las obras de Homero, tanto la *Ilíada* como la *Odisea*. Logró encontrar la ausencia del color azul y planteó que la percepción humana del color evolucionó progresivamente a medida que el ser humano desarrolló razonamiento y criterio para diferenciar su entorno, llamándose la *Teoría de la evolución del sentido del color*. Desde el plano biológico, esta diferencia se logra evidenciar al comparar especies: mientras que el perro posee una visión dicromática (por ese motivo observa una paleta más acotada), el ser humano cuenta con una visión tricromática. Dicha visión tricromática fue desarrollada evolutivamente por una necesidad de supervivencia vinculada a la alimentación para distinguir frutos maduros. Inspirado en ese vínculo entre alimentación y desarrollo en el uso de la razón, el modo de entrenamiento —utilizando estímulos como la brillantez de los LEDs con la acción sobre pulsadores y una recompensa de alimento para estimular el razonamiento de la mascota— busca, a fin de cuentas, que refine su óptica pudiendo desarrollar una percepción superadora en lo que es la paleta de colores que se observa en la realidad.

---

## 1. Hardware Obligatorio & Adicional

El sistema se basa en la placa de desarrollo STM32 y diversos periféricos para censado y actuación:

### Hardware Obligatorio
- **Placa de desarrollo:** NUCLEO-F103RB (ARM Cortex-M3).
- **Interfaz de usuario visual:** 2 módulos LED RGB.
- **Interfaz de usuario física:** 3 botones pulsadores.

### Hardware Adicional
- **Actuador:** 1 servomotor (controlado por PWM).
- **Módulo de comunicación remota:** Módulo Bluetooth HM-10 (UART).
- **Sensores Analógicos:**
  - 1 sensor de distancia (sensor ultrasónico HC-SR04).
  - 1 sensor de humedad (HW-390).

---

## 2. Programación Obligatoria & Adicional

El firmware del sistema se desarrolló bajo el paradigma *Bare Metal Event-Triggered*, con código estrictamente no bloqueante estructurado modularmente:

### Programación Obligatoria
- **Máquinas de Estados Finitos (FSM):** Arquitectura principal y submódulos divididos en estados bien definidos (`NORMAL`, `ENTRENAMIENTO`, `DISPENSANDO`, `BLOQUEADO_VENTANA`, `FALLA`).
- **GPIO:** Configuración y manejo de entradas digitales (botones pulsadores de control y respuesta de mascota con antirrebote por software no bloqueante) y salidas digitales (LEDs de estado y señales visuales de entrenamiento).
- **Soft RTC (`SysTick`):** Base de tiempos del sistema generada a partir de interrupciones del `SysTick` cada 1 ms, utilizada para temporización de tareas no bloqueantes, ventanas de respuesta en entrenamiento, duración de apertura del servomotor, parpadeo de LEDs y control de las ventanas temporales entre porciones.

### Programación Adicional
- **ADC (Conversión Analógica-Digital):** Lectura periódica y no bloqueante de los canales analógicos asociados al sensor de nivel de alimento y al sensor de humedad.
- **Timer en modo PWM:** Generación de señal PWM periódica (50 Hz con período de 20 ms) para controlar la apertura y cierre de la compuerta.
- **USART2 (UART):** Protocolo serie que se utiliza para la comunicación asincrónica con el módulo Bluetooth HM-10, permitiendo la configuración remota y monitoreo desde una aplicación móvil.

---

## 3. Pruebas de Integración

En esta sección se prueba el correcto funcionamiento de los módulos del firmware y periféricos del hardware según los casos de uso definidos (Dispensado nominal en modo normal, Recompensa por acierto en Modo Entrenamiento, Bloqueo por límite de porciones alcanzado y Bloqueo preventivo ante condición de falla por bajo nivel o humedad elevada).

- **Link al Video:** [Ver videos de pruebas en GitHub](https://github.com/MarinaGloc/tdse-tf_2026-2_01C-04/tree/informe_esqueleto_memoria/Videos)

---

## 4. Esquema Eléctrico y Vistas de Cableado

A continuación se presenta el conexionado final de los componentes del dispensador automático sobre la placa NUCLEO-F103RB.

<img width="576" height="1280" alt="1000034842" src="https://github.com/user-attachments/assets/797a7234-26c2-43e2-bdaa-2f46d241e9b2" />

*Figura 1: Vista de Cableado (Prototipo Físico)*

<img width="1600" height="1137" alt="1000034843" src="https://github.com/user-attachments/assets/c9ba56cd-da31-406a-b926-7070bff1893e" />

*Figura 2: Esquema Eléctrico*

---

## 5. Descripción del Comportamiento

Utilizando una Máquina de Estados Finitos (FSM) se gestiona la lógica del comportamiento del sistema, a través de los siguientes modos de operación:

- **Modo NORMAL (Alimentación Programada y Manual):** Es el estado por defecto en el que el sistema se encuentra monitoreando de forma continua a través de los sensores tanto la humedad como la cantidad del alimento. Una vez que se cumplen las condiciones y el contador de porciones no alcanzó el máximo permitido, la FSM transiciona a `DISPENSANDO`, donde el servomotor mediante PWM abre la compuerta durante un tiempo específico para alimentar a la mascota.
- **Modo ENTRENAMIENTO (Desafío Interactivo):** Se ingresa mediante el selector de modo. En este estado el sistema enciende el LED de estímulo y habilita una ventana de espera para que la mascota tome una respuesta. Si la respuesta es positiva dentro del tiempo válido, el sistema transiciona a `DISPENSANDO` para entregar una porción de refuerzo positivo. Pero si el tiempo expira sin respuesta o la decisión que tomó la mascota es incorrecta, no recibirá la porción.
- **Modo BLOQUEADO:** Cuando el contador de porciones (en el modo `NORMAL`) alcanza el número máximo configurado, el sistema prohíbe nuevas aperturas de la compuerta hasta que finalice dicha ventana temporal. Al cumplirse el tiempo de ventana, el contador se reinicia automáticamente y el sistema retorna al modo operativo activo por default.
- **Modo FALLA:** Si el sistema detecta que no hay stock suficiente o que la humedad del alimento no está en condiciones admisibles, transiciona a este estado de protección. En caso de estar en modo de `ENTRENAMIENTO` o `NORMAL` se aborta inmediatamente y se cierra la compuerta. Además, se señaliza visualmente con un LED que hay una falla y se reporta el motivo por UART hasta que se retorne a condiciones admisibles.

### 5.1 Diagrama de Estados (Statechart)

El siguiente diagrama representa la Máquina de Estados Finitos (FSM):

<img width="2091" height="931" alt="TPF_Export (1)" src="https://github.com/user-attachments/assets/361d8424-3972-4bda-99d3-8fa366e3c30b" />

*Figura 3: Diagrama de estados (Statechart)*

---

## 6. Salida (Console & Build Analyzer)

Reporte del uso de memoria generado tras la compilación del firmware.

- **Build Analyzer (Tamaños en bytes):**
  - `text` (Código y constantes en Flash): `[A COMPLETAR]`
  - `data` (Variables globales inicializadas): `[A COMPLETAR]`
  - `bss` (Variables globales sin inicializar): `[A COMPLETAR]`
- **Regiones de Memoria:**
  - `RAM`: `[A COMPLETAR]`
  - `FLASH`: `[A COMPLETAR]`

`[COMPLETAR: Pegar captura del Build Analyzer acá]`

---

## 7. Medición de Tiempos (WCET)

Fueron analizadas las tareas en el peor de los casos (WCET) para poder garantizar el correcto cumplimiento logrando que en cada *super-loop* se demore menos de 1 ms.

| Tarea / Función | Tiempo de ejecución (WCET) |
| :--- | :---: |
| `led_update()` | 9 µs |
| `sensores_update()` | 77 µs |
| `servo_update()` | 9 µs |
| `fsm_main_update()` | 17 µs |
| `Bluetooth()` | `[A COMPLETAR]` |

---

## 8. Factor de Uso (U)

El factor de uso o utilización de la CPU se define a partir de la sumatoria de la relación entre el tiempo de ejecución en el peor de los casos C<sub>i</sub> y el período de ejecución o de interrupción T<sub>i</sub> de cada tarea o evento en el sistema:

> **U = ∑ (C<sub>i</sub> / T<sub>i</sub>) = (C<sub>1</sub> / T<sub>1</sub>) + (C<sub>2</sub> / T<sub>2</sub>) + … + (C<sub>n</sub> / T<sub>n</sub>)**

**Factor de Uso (U) calculado:** `[A COMPLETAR]`

---

## 9. Medición y Análisis de Consumo

Si el sistema es alimentado con distintas tensiones puede entrar en modo de bajo consumo debido a un tiempo de inactividad.

| Condición de Alimentación | Modo de Trabajo | Consumo Medido (mA) | Observaciones |
| :--- | :--- | :---: | :--- |
| **3.3 V** | Normal (Sin bajo consumo) | `[A COMPLETAR]` | Sistema activo con todos los periféricos encendidos. |
| **3.3 V** | Sleep (Bajo consumo) | `[A COMPLETAR]` | CPU en Sleep. Esperando Wake-Up. |
| **5 V** | Normal (Sin bajo consumo) | `[A COMPLETAR]` | Sistema activo, alimentado desde pin de 5 V. |
| **5 V** | Sleep (Bajo consumo) | `[A COMPLETAR]` | CPU en Sleep, alimentado desde pin de 5 V. |

`[A COMPLETAR: Pegar capturas del osciloscopio]`
