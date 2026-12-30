// Pico SDK board definition: ioAmp60W rev A, RP2354A (QFN-60, 2 MB flash inside).
#ifndef _BOARDS_IOAMP60W_H
#define _BOARDS_IOAMP60W_H

pico_board_cmake_set(PICO_PLATFORM, rp2350)

#define IOAMP60W_REV_A
#define PICO_RP2350A 1

// Serial console on J15 (Debug Probe port U)
#define PICO_DEFAULT_UART 0
#define PICO_DEFAULT_UART_TX_PIN 0
#define PICO_DEFAULT_UART_RX_PIN 1

#define PICO_BOOT_STAGE2_CHOOSE_W25Q080 1
#ifndef PICO_FLASH_SPI_CLKDIV
#define PICO_FLASH_SPI_CLKDIV 2
#endif
pico_board_cmake_set_default(PICO_FLASH_SIZE_BYTES, (2 * 1024 * 1024))
#ifndef PICO_FLASH_SIZE_BYTES
#define PICO_FLASH_SIZE_BYTES (2 * 1024 * 1024)
#endif

pico_board_cmake_set_default(PICO_RP2350_A2_SUPPORTED, 1)
#ifndef PICO_RP2350_A2_SUPPORTED
#define PICO_RP2350_A2_SUPPORTED 1
#endif

#endif
