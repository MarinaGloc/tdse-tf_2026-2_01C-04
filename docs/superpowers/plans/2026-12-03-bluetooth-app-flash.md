# Bluetooth BLE, aplicación Android y Flash Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Permitir que una app Android configure el juego secuencial y consulte estadísticas mediante un HM-10, conservando la configuración en la Flash interna del STM32.

**Architecture:** El firmware separará reglas puras (`game`, `settings`, `protocol`, serialización) de adaptadores STM32 (`bluetooth_uart`, backend Flash). La app Kotlin tendrá una única pantalla y un cliente BLE dedicado para el servicio UART del HM-10.

**Tech Stack:** C11, STM32 HAL/CMSIS, CMake/CTest host, Kotlin, Android BLE GATT, Gradle Android.

**Spec:** `docs/superpowers/specs/2026-12-03-bluetooth-app-flash-design.md`

## Global Constraints

- HM-10 por USART2 a 9600 baudios, 8N1.
- Protocolo ASCII terminado en `\n`, líneas de hasta 79 caracteres.
- Dificultad 1–3 equivale a la longitud de una secuencia que debe repetirse en orden.
- El timeout se reinicia después de cada botón correcto.
- La última página Flash de 1 KiB, desde `0x0801FC00`, queda fuera del área del linker.
- La app será Android nativa de una pantalla; UUID HM-10 configurables con `FFE0/FFE1` predeterminados.
- La memoria externa y el buzzer permanecen fuera de alcance.

## Review Focus

- Secuencias con canales repetidos y timeout exactamente en el límite.
- Comandos fragmentados en varias recepciones BLE/UART o varios comandos en una recepción.
- Líneas desbordadas, números negativos, overflow decimal y sufijos extra.
- Corte de energía o registro Flash parcialmente escrito/corrupto.
- Reconexión BLE, permisos denegados y notificaciones fragmentadas en Android.

---

### Task 1: Juego secuencial por dificultad

**Files:**
- Modify: `TP_Dispenser_Mascotas/Core/Inc/game.h`
- Modify: `TP_Dispenser_Mascotas/Core/Src/game.c`
- Modify: `TP_Dispenser_Mascotas/Core/Src/app.c`
- Modify: `tests/test_main.c`

**Interfaces:**
- Produces: `game_start_sequence(game_t *, const uint8_t *, uint8_t, uint32_t)`, `game_update(game_t *, uint8_t, uint32_t)`, `game_presented_channel(const game_t *, uint32_t)` y configuración dinámica de timeout/dificultad.

- [ ] Escribir pruebas fallidas para presentación de longitudes 1–3, canales repetidos, orden correcto/incorrecto, timeout por paso y reinicio del timeout tras un botón correcto.
- [ ] Ejecutar CTest y confirmar fallos por comportamiento ausente.
- [ ] Implementar estados `IDLE/PRESENTING/WAITING_INPUT` sin esperas bloqueantes.
- [ ] Integrar generación de secuencias en `app.c` y mantener LEDs apagados durante la respuesta.
- [ ] Ejecutar la suite completa y confirmar éxito.

### Task 2: Configuración y protocolo textual

**Files:**
- Create: `TP_Dispenser_Mascotas/Core/Inc/settings.h`
- Create: `TP_Dispenser_Mascotas/Core/Src/settings.c`
- Create: `TP_Dispenser_Mascotas/Core/Inc/protocol.h`
- Create: `TP_Dispenser_Mascotas/Core/Src/protocol.c`
- Modify: `tests/CMakeLists.txt`
- Modify: `tests/test_main.c`

**Interfaces:**
- Produces: `settings_defaults`, `settings_validate`, `protocol_execute(line, context, response, capacity)` y callbacks de `SAVE`/estadísticas.

- [ ] Escribir pruebas fallidas para cada comando/respuesta, límites exactos, comandos desconocidos, negativos, overflow, espacios/sufijos y buffer de salida pequeño.
- [ ] Implementar valores, validación estricta y parser sin asignación dinámica.
- [ ] Ejecutar CTest y confirmar que configuración inválida nunca muta el estado.

### Task 3: Persistencia robusta en Flash interna

**Files:**
- Create: `TP_Dispenser_Mascotas/Core/Inc/settings_store.h`
- Create: `TP_Dispenser_Mascotas/Core/Src/settings_store.c`
- Create: `TP_Dispenser_Mascotas/Core/Inc/settings_flash.h`
- Create: `TP_Dispenser_Mascotas/Core/Src/settings_flash.c`
- Modify: `TP_Dispenser_Mascotas/STM32F103RBTX_FLASH.ld`
- Modify: `tests/CMakeLists.txt`
- Modify: `tests/test_main.c`

**Interfaces:**
- Produces: codificación/decodificación con magic, versión, longitud y CRC32; `settings_flash_load` y `settings_flash_save`.

- [ ] Escribir pruebas fallidas para round-trip, magic/versión/CRC/rangos inválidos y registro truncado.
- [ ] Implementar formato portable y backend host simulado.
- [ ] Reservar la última página reduciendo `FLASH LENGTH` de 128K a 127K.
- [ ] Implementar borrado/programación/verificación STM32 y fallback a defaults.
- [ ] Ejecutar CTest y compilación ARM completa.

### Task 4: UART no bloqueante y coordinación

**Files:**
- Create: `TP_Dispenser_Mascotas/Core/Inc/bluetooth_uart.h`
- Create: `TP_Dispenser_Mascotas/Core/Src/bluetooth_uart.c`
- Modify: `TP_Dispenser_Mascotas/Core/Src/main.c`
- Modify: `TP_Dispenser_Mascotas/Core/Src/app.c`
- Modify: `TP_Dispenser_Mascotas/Core/Inc/app.h`
- Modify: `tests/CMakeLists.txt`
- Modify: `tests/test_main.c`

**Interfaces:**
- Consumes: `huart2`, protocolo, store y APIs de estadísticas.
- Produces: acumulador de líneas probado en host y adaptador HAL RX por interrupción/TX con cola corta.

- [ ] Escribir pruebas fallidas para recepción fragmentada, múltiples líneas, CRLF, overflow y recuperación posterior.
- [ ] Implementar acumulador y adaptador USART2 a 9600 baudios.
- [ ] Aplicar settings al próximo desafío/límite, cargar al inicio y guardar sólo con `SAVE`.
- [ ] Ejecutar suite y compilación ARM forzada sin advertencias del código propio.

### Task 5: Aplicación Android HM-10

**Files:**
- Create: `mobile/DispenserMascotas/settings.gradle.kts`
- Create: `mobile/DispenserMascotas/build.gradle.kts`
- Create: `mobile/DispenserMascotas/app/build.gradle.kts`
- Create: `mobile/DispenserMascotas/app/src/main/AndroidManifest.xml`
- Create: `mobile/DispenserMascotas/app/src/main/java/.../MainActivity.kt`
- Create: `mobile/DispenserMascotas/app/src/main/java/.../Hm10BleClient.kt`
- Create: `mobile/DispenserMascotas/app/src/main/java/.../Protocol.kt`
- Create: `mobile/DispenserMascotas/app/src/main/res/layout/activity_main.xml`
- Create: `mobile/DispenserMascotas/app/src/test/java/.../ProtocolTest.kt`

**Interfaces:**
- Consumes: UUID `FFE0/FFE1` y protocolo de Tasks 2/4.
- Produces: búsqueda/conexión BLE, lectura/escritura de configuración y presentación de estadísticas.

- [ ] Crear pruebas Kotlin del parser de `CONFIG`, `STATS`, `OK` y `ERROR` antes de implementarlo.
- [ ] Implementar permisos Android 12+, descubrimiento, conexión, notificaciones y escrituras fragmentadas.
- [ ] Implementar pantalla única con validación local de rangos y estados de conexión/error.
- [ ] Compilar/testear con Gradle si se dispone de Android SDK; si no, documentar el requisito verificable sin afirmar build.

### Task 6: Documentación, verificación y entrega local

**Files:**
- Modify: `TP_Dispenser_Mascotas/CONEXIONES.md`
- Create: `mobile/DispenserMascotas/README.md`
- Modify: `README.md`
- Modify: `Informe_de_Avance.md`

- [ ] Documentar HM-10: VCC compatible, GND común, PA2→RX y PA3←TX, señales de 3,3 V.
- [ ] Documentar protocolo, instalación de la app, permisos, calibración de UUID y prueba extremo a extremo.
- [ ] Mantener requisitos en 🟡 hasta validación física y registrar qué está implementado en software.
- [ ] Ejecutar CTest, build ARM forzado, build Android si está disponible y `git diff --check`.
- [ ] Solicitar revisión independiente y corregir hallazgos importantes con RED→GREEN.
