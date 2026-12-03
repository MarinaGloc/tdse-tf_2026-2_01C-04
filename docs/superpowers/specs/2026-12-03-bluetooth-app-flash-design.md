# Diseño de Bluetooth BLE, aplicación Android y configuración Flash

## Intención

Agregar al proyecto `TP_Dispenser_Mascotas` una interfaz inalámbrica sencilla para configurar el juego y consultar estadísticas. Un módulo HM-10 funcionará como puente transparente BLE–UART; la configuración se conservará en la Flash interna del STM32F103RB.

## Alcance

- USART2 entre STM32 y HM-10 a 9600 baudios, 8N1, sin control de flujo.
- Recepción no bloqueante de comandos de texto terminados en `\n`, con tolerancia a `\r\n`.
- Aplicación Android nativa en Kotlin para buscar/conectar el HM-10, editar configuración y consultar estadísticas.
- Persistencia de tiempo límite, dificultad y límite de premios en la última página de Flash interna.
- Recuperación automática al arrancar y uso de valores predeterminados si el registro no es válido.
- Documento de conexión y uso.

## Fuera de alcance

- iOS, Flutter y publicación en tiendas.
- Memoria EEPROM/Flash externa.
- Emparejamiento seguro, cifrado de aplicación o actualización remota.
- Historial de sesiones; sólo se consultan los contadores acumulados desde el último encendido.

## Configuración y dificultad

| Campo | Rango | Predeterminado | Efecto |
|---|---:|---:|---|
| Tiempo límite | 1000–60000 ms | 30000 ms | Máximo para responder al desafío |
| Dificultad | 1–3 | 2 | Cantidad de LEDs de la secuencia y botones que deben responderse en orden |
| Límite de premios | 1–100 | 5 | Máximo dentro de la ventana actual de una hora |

Los cambios válidos se aplican al siguiente desafío. El comando `SAVE` persiste el conjunto actual en Flash.

## Mecánica del desafío por dificultad

- El firmware genera una secuencia de 1, 2 o 3 canales según la dificultad. Un canal puede repetirse dentro de una secuencia.
- Durante la presentación se enciende un LED por vez durante 500 ms, con una separación apagada de 250 ms.
- Al terminar la presentación, todos los LEDs quedan apagados y comienza la etapa de respuesta.
- La mascota debe presionar los botones en el mismo orden en que se encendieron los LEDs.
- El tiempo límite configurado se aplica a cada respuesta individual y se reinicia después de cada botón correcto.
- Un botón incorrecto o el vencimiento del tiempo de cualquier paso registra un error y finaliza el desafío.
- Completar toda la secuencia registra un acierto y solicita una porción al dispensador.

## Protocolo textual

Todos los mensajes son ASCII y terminan en salto de línea.

| Comando de la app | Respuesta del STM32 |
|---|---|
| `GET CONFIG` | `CONFIG TIMEOUT=30000 DIFFICULTY=2 LIMIT=5` |
| `SET TIMEOUT 10000` | `OK` o `ERROR RANGE` |
| `SET DIFFICULTY 3` | `OK` o `ERROR RANGE` |
| `SET LIMIT 8` | `OK` o `ERROR RANGE` |
| `SAVE` | `OK` o `ERROR FLASH` |
| `GET STATS` | `STATS HITS=12 ERRORS=4 PORTIONS=5 REJECTED=1` |

Comandos desconocidos o líneas mayores a 79 caracteres devuelven `ERROR COMMAND`. El parser no acepta valores parciales, negativos ni sufijos extra.

## HM-10 y Android

- El HM-10 se alimenta según la tensión admitida por la placa del módulo; sus señales UART deben trabajar a 3,3 V.
- PA2/USART2_TX se conecta a RX del HM-10 y PA3/USART2_RX a TX del HM-10, con GND común.
- La app busca el servicio de UART BLE del HM-10. Se usarán por defecto el servicio `FFE0` y la característica `FFE1`, pero los UUID quedarán centralizados para adaptarlos a clones.
- La app solicita permisos BLE según la versión de Android, muestra dispositivos encontrados, conecta uno, habilita notificaciones y divide escrituras según el tamaño permitido por GATT.

La pantalla única tendrá: estado de conexión, selector de dispositivo, campos de tiempo/dificultad/límite, botones Leer configuración, Guardar y Actualizar estadísticas, y tarjetas para aciertos, errores, porciones y rechazos.

## Persistencia Flash

- Se reserva la última página de 1 KiB del STM32F103RB: `0x0801FC00`–`0x0801FFFF`.
- El linker se ajusta para que el firmware no ocupe esa página.
- El registro contiene magic, versión, longitud, los tres campos configurables y CRC32.
- Para guardar: validar, desbloquear Flash, borrar una página, programar por medias palabras, comprobar lo escrito y bloquear Flash.
- Para cargar: verificar magic, versión, longitud, rangos y CRC antes de aplicar.
- Sólo `SAVE` escribe Flash para evitar desgaste por cada cambio temporal.

## Estructura

- `settings`: valores, validación y aplicación al juego secuencial y al dispensador.
- `settings_store`: serialización, CRC y backend Flash; backend simulado en pruebas host.
- `protocol`: parser y formateo de respuestas sin dependencia HAL.
- `bluetooth_uart`: buffers RX/TX no bloqueantes sobre USART2.
- `app.c`: coordinación con los módulos actuales.
- `mobile/DispenserMascotas`: aplicación Android Kotlin con capa BLE y una actividad/pantalla.

## Criterios de aceptación

- Todos los comandos válidos producen la respuesta definida y los inválidos no cambian configuración.
- Las dificultades 1, 2 y 3 presentan y validan secuencias de esa longitud; cada respuesta correcta reinicia su tiempo límite.
- La configuración guardada sobrevive a reinicio y un registro corrupto carga valores predeterminados.
- La recepción UART no bloquea el juego, sensores ni dispensador.
- La app puede conectar un HM-10, leer/editar/guardar configuración y mostrar estadísticas.
- Firmware y pruebas host compilan sin advertencias del código propio; la app compila con Gradle si el SDK Android está disponible.
