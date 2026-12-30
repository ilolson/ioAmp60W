cmake_minimum_required(VERSION 3.20)

set(PICO_BOARD ioamp60w)
list(APPEND PICO_BOARD_HEADER_DIRS ${CMAKE_CURRENT_LIST_DIR}/boards)
if(NOT DEFINED PICO_SDK_PATH AND NOT DEFINED ENV{PICO_SDK_PATH})
  message(FATAL_ERROR "Build with ./build.sh, or set PICO_SDK_PATH")
endif()
if(NOT DEFINED PICO_SDK_PATH)
  set(PICO_SDK_PATH $ENV{PICO_SDK_PATH})
endif()
include(${PICO_SDK_PATH}/external/pico_sdk_import.cmake)

project(ioAmp60W C CXX ASM)
set(CMAKE_C_STANDARD 11)
pico_sdk_init()

set(SPEAKER_OHMS 4 CACHE STRING "Lowest speaker impedance connected, in ohms")

add_executable(ioamp60w
  src/main.c src/control.c src/power_fsm.c src/limits.c src/buttons.c src/tas2780.c
  src/audio.c src/pdm.c src/leds.c src/led_limit.c src/console.c
  src/usb_audio.c src/usb_descriptors.c src/usb_host_guess.c)

foreach(p tdm mic leds)
  pico_generate_pio_header(ioamp60w ${CMAKE_CURRENT_LIST_DIR}/src/${p}.pio)
endforeach()

target_include_directories(ioamp60w PRIVATE src)
target_compile_definitions(ioamp60w PRIVATE SPEAKER_OHMS=${SPEAKER_OHMS}.0f)
set_property(SOURCE src/main.c src/control.c src/power_fsm.c src/limits.c src/buttons.c src/tas2780.c
  src/audio.c src/pdm.c src/leds.c src/led_limit.c src/console.c src/usb_audio.c src/usb_descriptors.c
  APPEND PROPERTY COMPILE_OPTIONS -Wall -Wextra -Wdouble-promotion)
target_link_libraries(ioamp60w PRIVATE
  pico_stdlib pico_multicore pico_unique_id
  hardware_adc hardware_dma hardware_i2c hardware_pio hardware_watchdog
  tinyusb_device)

pico_set_program_name(ioamp60w "ioAmp60W")
pico_enable_stdio_uart(ioamp60w 0)
pico_enable_stdio_usb(ioamp60w 0)
pico_add_extra_outputs(ioamp60w)
