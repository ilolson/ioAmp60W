// Pins and fixed hardware facts for ioAmp60W rev A.
// Pin source: docs/revA_signal_sheets.md section 1, checked against the PCB.
#pragma once

#define PIN_BCLK          2   // FSYNC must be the next pin (PIO side-set)
#define PIN_FSYNC         3
#define PIN_AMP1_SDZ      4
#define PIN_TDM_SDOUT     5   // amps -> MCU
#define PIN_TDM_SDIN      6   // MCU -> amps
#define PIN_LED_DATA4     7   // LED strip pads J18
#define PIN_AMP_SDA       8   // I2C0
#define PIN_AMP_SCL       9
#define PIN_PD_SDA        10  // I2C1
#define PIN_PD_SCL        11
#define PIN_AMP2_SDZ      12
#define PIN_LED_DATA1     13  // three LED lines on 13, 14, 15
#define PIN_AMP_PWR_EN    16  // eFuse enable, high = on
#define PIN_AMP_PWR_OK    17  // high = amp supply good
#define PIN_AMP_PWR_FLT_N 18  // low = eFuse fault
#define PIN_VBUS_DET      19  // high = audio USB plugged in
#define PIN_MIC_CLK       20
#define PIN_MIC_DATA      21
#define PIN_AMP_IRQ_N     25
#define PIN_V20_SENSE     26  // ADC0, +20V / 16
#define PIN_AMP_ISNS      27  // ADC1, current through the eFuse: both amps, not the LEDs
#define PIN_BUCK_TEMP     28  // ADC2, thermistor TH1 beside the 5 V converter
#define PIN_BTN_ADC       29  // ADC3, volume buttons SW3 and SW4

#define V20_DIVIDER       16
#define AMP_ISNS_V_PER_A  (680 * 182e-6f)   // R42 x monitor gain, about +/-10 % (tps25947 p.34)

// 7-bit I2C addresses. TI prints the amps as 0x70 / 0x72 (already shifted).
#define AMP1_ADDR         0x38
#define AMP2_ADDR         0x39
#define PD_ADDR           0x20

// 12 MHz x 86 / 7 = 147.428571 MHz. Every audio clock is a whole division:
//   BCLK = /24 = 6.143 MHz, frame rate = BCLK/128 = 47991.07 Hz,
//   mic clock = /48 = 3.071 MHz (64 mic bits per audio sample).
#define PLL_VCO_HZ        1032000000u
#define PLL_POSTDIV1      7
#define PLL_POSTDIV2      1
#define SYSCLK_PER_FRAME  3072u
#define FRAME_RATE_HZ     47991.0714f

#define BLOCK_FRAMES      48  // audio is processed in 1 ms blocks

#define LED_ROWS          3
#define LED_COLS          12
