# Aplicación Android

1. Instalar Android Studio y abrir esta carpeta (`aplicacion-movil`).
2. Esperar la sincronización de Gradle y ejecutar en un teléfono Android con Bluetooth LE.
3. Encender el equipo, tocar **Buscar HM-10**, elegir el módulo y conectar.
4. Configurar tiempo, dificultad y límite; **Aplicar y guardar** persiste los datos en la Flash interna del STM32.

La dificultad 1–3 indica cuántos LEDs componen la secuencia. Después de cada botón correcto vuelve a comenzar el tiempo límite.

La pantalla también permite consultar el nivel, la humedad y el estado del alimento. El estado se informa como `BUENO` hasta 60 % de humedad y `HUMEDO` por encima de ese valor; el umbral deberá calibrarse con el sensor físico.

El protocolo de texto usa exclusivamente comandos en español: `OBTENER CONFIGURACION`, `OBTENER ESTADISTICAS`, `OBTENER SENSORES`, `ESTABLECER ...` y `GUARDAR`.
