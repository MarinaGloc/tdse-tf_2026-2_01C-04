# Dispensador simulado y sensores Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Implementar el juego de cuatro canales, el dispensador limitado simulado con LED RGB/PWM y dos sensores ADC en la STM32F103RB.

**Architecture:** Las reglas independientes del hardware vivirán en módulos C pequeños y comprobables en host. Adaptadores HAL conectarán esas reglas con GPIO, TIM3 y ADC1, y `main.c` sólo inicializará periféricos y ejecutará actualizaciones periódicas no bloqueantes.

**Tech Stack:** C11, STM32 HAL F1, STM32CubeIDE, Clang host y CTest/CMake para pruebas.

**Spec:** `docs/superpowers/specs/2026-12-03-dispensador-sensores-design.md`

## Global Constraints

- No implementar buzzer ni tonos (requisitos 1.2 y 1.5 fuera de alcance).
- No implementar app móvil, Bluetooth ni Flash.
- No usar esperas bloqueantes para antirrebote, parpadeo, entrega o ventanas.
- Tratar el RGB inicialmente como común cátodo y centralizar su polaridad.
- No incluir `.metadata`, `Debug`, `Release` ni artefactos generados en Git.
- No usar `codex` en el nombre de rama, commits ni PR.

## Review Focus

- Cruce de `HAL_GetTick()` al desbordar `uint32_t`: los temporizadores deben seguir venciendo correctamente.
- Límite cero o ventana cero: la configuración debe rechazarse o normalizarse sin dispensar ilimitadamente.
- Pulsadores sostenidos: un flanco debe contar una sola respuesta.
- Calibración ADC invertida o con extremos iguales: no debe dividir por cero y debe saturar 0–100 %.
- Solicitudes simultáneas por acierto y B1: no deben contar dos porciones durante una entrega activa.

---

### Task 1: Base versionable y arnés de pruebas

**Files:**
- Create: `.gitignore`
- Create: `tests/CMakeLists.txt`
- Create: `tests/test_main.c`
- Track: `TP_Dispenser_Mascotas/.cproject`, `.project`, `.mxproject`, `.settings/`, `Core/`, `Drivers/`, linker script and `.ioc`

**Interfaces:**
- Consumes: proyecto STM32CubeIDE generado.
- Produces: ejecutable `firmware_tests` y macro simple de aserción para pruebas host.

- [ ] **Step 1: Crear una prueba de humo que falle al no existir todavía los módulos de dominio**
- [ ] **Step 2: Ejecutar `cmake -S tests -B build-tests && cmake --build build-tests && ctest --test-dir build-tests --output-on-failure` y confirmar el fallo esperado**
- [ ] **Step 3: Añadir el arnés mínimo y reglas de exclusión para metadatos/artefactos**
- [ ] **Step 4: Ejecutar el arnés y confirmar que compila sin ocultar advertencias**
- [ ] **Step 5: Commit `chore: prepare firmware project and host tests`**

### Task 2: Reglas del dispensador y límite de premios

**Files:**
- Create: `TP_Dispenser_Mascotas/Core/Inc/dispenser.h`
- Create: `TP_Dispenser_Mascotas/Core/Src/dispenser.c`
- Modify: `tests/test_main.c`
- Modify: `tests/CMakeLists.txt`

**Interfaces:**
- Produces: `dispenser_init(dispenser_t *, dispenser_config_t, uint32_t)`, `dispenser_request(dispenser_t *, uint32_t)`, `dispenser_update(dispenser_t *, uint32_t)`, `dispenser_state(const dispenser_t *)`, `dispenser_delivered(const dispenser_t *)`, `dispenser_rejected(const dispenser_t *)`.

- [ ] **Step 1: Probar entrega aceptada, rechazo por límite, renovación de ventana, solicitud durante entrega, límite/ventana inválidos y cruce de tick**
- [ ] **Step 2: Ejecutar CTest y verificar que falla porque la API no existe**
- [ ] **Step 3: Implementar la máquina `AVAILABLE/DISPENSING/BLOCKED` con duración de entrega y contadores**
- [ ] **Step 4: Ejecutar CTest y confirmar todas las pruebas verdes**
- [ ] **Step 5: Commit `feat: add limited dispenser state machine`**

### Task 3: Reglas de sensado y normalización ADC

**Files:**
- Create: `TP_Dispenser_Mascotas/Core/Inc/sensors.h`
- Create: `TP_Dispenser_Mascotas/Core/Src/sensors.c`
- Modify: `tests/test_main.c`
- Modify: `tests/CMakeLists.txt`

**Interfaces:**
- Produces: `sensor_percent(uint16_t raw, sensor_calibration_t)`, `sensors_set_raw(sensor_readings_t *, uint16_t, uint16_t)` y getters crudos/porcentuales.

- [ ] **Step 1: Probar extremos, punto medio, saturación, calibración invertida e inválida**
- [ ] **Step 2: Ejecutar CTest y verificar el fallo por API ausente**
- [ ] **Step 3: Implementar normalización entera segura y almacenamiento de ambas lecturas**
- [ ] **Step 4: Ejecutar CTest y confirmar todas las pruebas verdes**
- [ ] **Step 5: Commit `feat: add analog sensor normalization`**

### Task 4: Juego de cuatro canales

**Files:**
- Create: `TP_Dispenser_Mascotas/Core/Inc/game.h`
- Create: `TP_Dispenser_Mascotas/Core/Src/game.c`
- Modify: `tests/test_main.c`
- Modify: `tests/CMakeLists.txt`

**Interfaces:**
- Consumes: devolución booleana de `game_update` para solicitar una porción.
- Produces: `game_init(game_t *, game_config_t)`, `game_start(game_t *, uint8_t, uint32_t)`, `game_update(game_t *, uint8_t, uint32_t)`, estado LED objetivo y getters de aciertos/errores.

- [ ] **Step 1: Probar inicio válido, acierto, botón incorrecto, timeout, pulsación sostenida, canal inválido y cruce de tick**
- [ ] **Step 2: Ejecutar CTest y verificar el fallo por API ausente**
- [ ] **Step 3: Implementar la máquina inactiva/activa con tiempos absolutos por resta sin signo**
- [ ] **Step 4: Ejecutar CTest y confirmar todas las pruebas verdes**
- [ ] **Step 5: Commit `feat: add four-channel training game`**

### Task 5: Integración HAL, pines y LED RGB

**Files:**
- Modify: `TP_Dispenser_Mascotas/TP_Dispenser_Mascotas.ioc`
- Modify: `TP_Dispenser_Mascotas/Core/Inc/main.h`
- Modify: `TP_Dispenser_Mascotas/Core/Src/main.c`
- Modify: `TP_Dispenser_Mascotas/Core/Src/stm32f1xx_hal_msp.c`
- Modify: `TP_Dispenser_Mascotas/Core/Src/stm32f1xx_it.c` only if generated interrupt support requires it
- Create: `TP_Dispenser_Mascotas/Core/Inc/app.h`
- Create: `TP_Dispenser_Mascotas/Core/Src/app.c`

**Interfaces:**
- Consumes: APIs de Tasks 2–4, GPIO PC0–PC7, ADC1 PA0/PA1, TIM3_CH3 PB0, RGB PB1/PB10 y B1 PC13.
- Produces: `app_init()` y `app_update(uint32_t now_ms)` llamados desde `main`.

- [ ] **Step 1: Añadir una prueba host de adaptador con GPIO/ADC/PWM falsos para acierto→entrega, B1→entrega y doble solicitud**
- [ ] **Step 2: Ejecutar CTest y confirmar el fallo por integración ausente**
- [ ] **Step 3: Configurar el `.ioc` y código generado para ADC1 scan de dos canales y TIM3 PWM a 1 kHz**
- [ ] **Step 4: Implementar `app` no bloqueante, antirrebote a 20 ms, parpadeo a 250 ms, entrega a 1 s y muestreo ADC periódico**
- [ ] **Step 5: Ejecutar CTest, luego compilar el firmware con las herramientas STM32CubeIDE disponibles y resolver advertencias del código propio**
- [ ] **Step 6: Commit `feat: integrate game dispenser and sensors`**

### Task 6: Documentación y entrega

**Files:**
- Create: `TP_Dispenser_Mascotas/CONEXIONES.md`
- Modify: `README.md`
- Modify: `Informe_de_Avance.md`

**Interfaces:**
- Consumes: asignación final de pines y comportamiento verificado.
- Produces: tabla de cableado, notas de resistencias/alimentación, procedimiento de prueba y estado actualizado de requisitos.

- [ ] **Step 1: Documentar conexiones exactas, RGB común cátodo, resistencias de 220–330 Ω y masa compartida**
- [ ] **Step 2: Documentar cómo simular desafío, entrega programada, límite y sensores**
- [ ] **Step 3: Actualizar estados únicamente para requisitos realmente demostrados**
- [ ] **Step 4: Ejecutar CTest y compilación completa de firmware nuevamente**
- [ ] **Step 5: Revisar `git diff --check`, archivos rastreados y ausencia de metadatos/artefactos**
- [ ] **Step 6: Commit `docs: add wiring and verification guide`**
- [ ] **Step 7: Revisión independiente, corrección de hallazgos importantes, push y PR nuevo**
