cmake_minimum_required(VERSION 3.20)
project(firmware_tests C)

enable_testing()
add_executable(firmware_tests
  test_main.c
  ../TP_Dispenser_Mascotas/Core/Src/dispenser.c
  ../TP_Dispenser_Mascotas/Core/Src/sensors.c
  ../TP_Dispenser_Mascotas/Core/Src/game.c)
target_sources(firmware_tests PRIVATE ../TP_Dispenser_Mascotas/Core/Src/button_filter.c)
target_sources(firmware_tests PRIVATE ../TP_Dispenser_Mascotas/Core/Src/settings.c ../TP_Dispenser_Mascotas/Core/Src/settings_store.c ../TP_Dispenser_Mascotas/Core/Src/protocol.c)
target_include_directories(firmware_tests PRIVATE ../TP_Dispenser_Mascotas/Core/Inc)
target_compile_features(firmware_tests PRIVATE c_std_11)
if(MSVC)
  target_compile_options(firmware_tests PRIVATE /W4 /WX)
else()
  target_compile_options(firmware_tests PRIVATE -Wall -Wextra -Werror -pedantic)
endif()
add_test(NAME firmware_tests COMMAND firmware_tests)
