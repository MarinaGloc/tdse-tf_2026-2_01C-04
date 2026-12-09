cmake_minimum_required(VERSION 3.20)
project(firmware_tests C)

enable_testing()
add_executable(pruebas_firmware
  pruebas_firmware.c
  ../TP_Dispenser_Mascotas/Core/Src/dispensador.c
  ../TP_Dispenser_Mascotas/Core/Src/sensores.c
  ../TP_Dispenser_Mascotas/Core/Src/juego.c)
target_sources(pruebas_firmware PRIVATE ../TP_Dispenser_Mascotas/Core/Src/filtro_boton.c)
target_sources(pruebas_firmware PRIVATE ../TP_Dispenser_Mascotas/Core/Src/configuracion.c ../TP_Dispenser_Mascotas/Core/Src/almacenamiento_configuracion.c ../TP_Dispenser_Mascotas/Core/Src/protocolo.c)
target_sources(pruebas_firmware PRIVATE ../TP_Dispenser_Mascotas/Core/Src/indicador_juego.c)
target_sources(pruebas_firmware PRIVATE ../TP_Dispenser_Mascotas/Core/Src/monitor_humedad.c)
target_include_directories(pruebas_firmware PRIVATE ../TP_Dispenser_Mascotas/Core/Inc)
target_compile_features(pruebas_firmware PRIVATE c_std_11)
if(MSVC)
  target_compile_options(pruebas_firmware PRIVATE /W4 /WX)
else()
  target_compile_options(pruebas_firmware PRIVATE -Wall -Wextra -Werror -pedantic)
endif()
add_test(NAME pruebas_firmware COMMAND pruebas_firmware)
