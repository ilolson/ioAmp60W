# Rev A: amps, MCU, microphones and audio USB

Page numbers are PDF pages. AMP = tas2780.pdf, RP = rp2350.pdf, MIC = infineon-im72d128-datasheet-en.pdf, ESD = DS_usblc6-2.pdf, LDO18 = lp5912.pdf, USBC = usb4105.pdf. **[calc]** marks a hand calculation, **[judgement]** a choice no datasheet settles.

The LED sheet is not drawn. Only GPIO13 (TP39) and the +5V_LED rail are reserved for it.

## 1. RP2354A pin map

Pin numbers: RP p.1333 to 1336. Functions: RP p.18, p.19.

| GPIO | Pin | Net | Goes to |
|---|---|---|---|
| 0, 1 | 2, 3 | UART_TX, UART_RX | J15 through R80, R79 (UART0) |
| 2 | 4 | BCLK_MCU, then R65 33R, TDM_BCLK | Both amps |
| 3 | 5 | FSYNC_MCU, then R66 33R, TDM_FSYNC | Both amps |
| 4 | 7 | AMP1_SDZ | Amp 1 shutdown, active low |
| 5 | 8 | TDM_SDOUT | IV sense from both amps |
| 6 | 9 | SDIN_MCU, then R67 33R, TDM_SDIN | Audio to both amps |
| 8, 9 | 12, 13 | AMP_SDA, AMP_SCL | Amps (I2C0) |
| 10, 11 | 14, 15 | PD_SDA, PD_SCL | TPS25730A (I2C1) |
| 12 | 16 | AMP2_SDZ | Amp 2 shutdown, active low |
| 13 | 17 | LED_DATA | TP39, reserved |
| 16, 17, 18 | 27, 28, 29 | AMP_PWR_EN, AMP_PWR_OK, AMP_PWR_FLT_N | eFuse U14 |
| 19 | 31 | VBUS_DET | Audio USB detect (also the pin's USB VBUS DET function) |
| 20 | 32 | MIC_CLK_MCU, then R68 33R, MIC_CLK | MK1 |
| 21 | 33 | MIC_DATA | MK1 through R71 |
| 22, 23, 24 | 34, 35, 36 | BMIC_SCK, BMIC_WS, BMIC_SD | Backup I2S mic header J14 |
| 25 | 37 | AMP_IRQ_N | Both amps, open drain |
| 26 (ADC0) | 40 | V20_SENSE | +20V divider |
| 7, 14, 15, 27, 28, 29 | 10, 18, 19, 41, 42, 43 | Spare | J16, with +3V3 and GND |

### Changes to the main sheet

| Item | Change |
|---|---|
| U3, R1, R9, R10 | Removed. The RP2354A has its flash inside (RP p.1328) |
| C2 | Kept. Place at U1 pin 54: that pin now also feeds the flash (RP p.1329) |
| QSPI pins 55 to 59 | Marked unconnected. Keep them without tracks (RP p.1329) |
| BOOTSEL | Unchanged: QSPI_SS, R6 1k, SW1, GND |
| J2, J3 (36-pin headers) | Removed: they would hang stubs on every audio clock. J15 (serial) and J16 (spare GPIO) replace them |
| J1, C1 | Removed with the micro-USB port. J17 and C74 replace them |
| Core regulator, L1, crystal, decoupling | Same connections and values as before: 128 pins compared. Only the two SWD lines at J4 changed, through R77 and R78 |

### Debug connectors

Both match the Raspberry Pi Debug Probe: horizontal JST-SH, SM03B-SRSS-TB, straight-through 3-pin cable. Source: Raspberry Pi 3-pin Debug Connector Specification, RP-003139-SP (https://datasheets.raspberrypi.com/debug/debug-connector-specification.pdf), p.1 to p.4.

| Pin | J4 (SWD, probe port D) | J15 (UART, probe port U) |
|---|---|---|
| 1 | SWCLK, R77, TP49 | UART_RX, into this board, R79, TP51 |
| 2 | GND | GND |
| 3 | SWD, R78, TP50 | UART_TX, out of this board, R80, TP52 |

- R77 to R80 are 100R, placed close to U1 (spec p.2). The test points are on the connector side, with TP53 as ground.
- Print "SWD" and "UART" beside the connectors: the two plugs are identical (spec p.4).
- The probe does not power the board.
- J15 uses `CustomLibs/ioAmp60W.pretty/SM03B-SRSS-TB`, the same pads as J4 already has on the board.
- J11 (5 V input, DNP), J14 (backup mic) and J16 (spare GPIO) stay 2.54 mm.

### +20V sense

R69 150k and R70 10k divide by 16: 20 V reads 1.25 V. C70 1 uF filters it (about 9 ms). GPIO26 is not a 5 V tolerant pin, and may only see 0.5 V while +3V3 is off (RP p.1336). The ratio keeps it below that up to 8 V. During the step to 20 V the buck and C70 race each other, so a short excess is possible, limited to about 0.13 mA by R69 **[calc]**. Measure this at first power-up.

### Chip version

Order RP2354A stepping **A3 or later**. On A2, a floating input can leak about 120 uA and sit near 2.2 V (RP p.1359); the VBUS_DET divider is far too weak to overcome that. Fixed in A3 (RP p.1350).

## 2. Amps (U15, U16)

| Pin | Name | Connection | Source |
|---|---|---|---|
| 28 | PVDD | +20V_AMP; 2 x 22 uF 35 V + 100 nF | AMP p.81, p.82 |
| 26 | PVDD_SNS | 1k from +20V_AMP, 10 nF to GND | AMP p.81, p.82 |
| 27 | VBAT1S | 1 uF + 100 nF. 0R link to +5V **not fitted** | AMP p.81, p.87 |
| 24, 34 | AVDD | +1V8 through 1R; 4.7 uF | AMP p.82 |
| 20 | IOVDD | +3V3; 1 uF | AMP p.4, p.82 |
| 10 | DREG | 1 uF, nothing else | AMP p.3, p.82 |
| 4, 30 | BST_P, BST_N | 100 nF to OUT_P, OUT_N | AMP p.3, p.82 |
| 3, 29 | OUT_P, OUT_N | 0R link (ferrite position), then speaker | AMP p.82 |
| 5, 1 and 31 | VSNS_P, VSNS_N | Speaker side of the ferrite, through 0R | AMP p.27, p.88 |
| 23 | ADDR | U15: GND. U16: 470R 1% to GND | AMP p.17 |
| 12 | SDOUT | 33R, then shared TDM_SDOUT | AMP p.20 |
| 6 | ICC | Joined between the amps | AMP p.26 |
| 21 | IRQZ | Shared, 10k to +3V3 | AMP p.3 |
| 22 | SDZ | 10k to GND, one GPIO per amp | AMP p.87 |
| 11 | BYP_EN | Unused | AMP p.3 |
| 2, 7, 25 | PGND, GND, DGND | GND | AMP p.3 |
| 8, 9, 16, 17 | NC | Unconnected | AMP p.3 |

- **I2C address trap:** TI prints 0x70 and 0x72 already shifted left (AMP p.17). Most drivers, including the Pico SDK, want the 7-bit form: **0x38 and 0x39**.
- **+1V8 capacitance [judgement]:** the regulator allows 10 uF (LDO18 p.7) and the total is 10.4 uF nominal. The 1R parts separate the amp capacitors from it and cost about 10 mV. TI does not describe this arrangement, so check +1V8 for ringing.
- **Two 22 uF per amp [judgement]:** TI asks for one, 22 uF minimum. Ceramics lose much of their value at 20 V.

## 3. Microphones

| MK1 pin | Name | Connection | Source |
|---|---|---|---|
| 1 | DATA | R71 100R, MIC_DATA | MIC p.10, p.11 |
| 2 | VDD | +3V3; 1 uF + 100 nF | MIC p.7, p.10 |
| 3 | CLOCK | MIC_CLK | MIC p.11 |
| 4 | SELECT | GND: data driven on the falling edge | MIC p.10 |
| 5 | GND | GND | MIC p.11 |

The footprint was redrawn from MIC p.12: 0.8 mm unplated hole, ground ring 1.16 to 2.08 mm, six paste segments. The gap from hole edge to copper is 0.18 mm, so check it against the board maker's limit.

J14 (backup I2S mic): 1 +3V3, 2 GND, 3 SCK, 4 WS, 5 SD, 6 GND (L/R select). Module pin orders differ.

## 4. Audio USB

| Part | Connection | Source |
|---|---|---|
| J17 A5, B5 | 5.1k 1% to GND each | Your spec |
| J17 D+, D- | U17 pins 1 and 3, out on 6 and 4, then R7 and R8 (27R) at U1 | ESD p.1, RP p.17 |
| VBUS_AUDIO | C74 1 uF, divider, TP45 only. Not joined to any board rail | Your spec |
| R75 100k, R76 150k | 5.5 V gives 3.30 V, below the 3.63 V limit with the board off. 4.4 V gives 2.6 V, above the 2.0 V high level | RP p.1336, p.1337 |
| U17 pin 5 | 100 nF to GND. 0R link R74 to VBUS_AUDIO **not fitted** | See below |

**R74 differs from ST's drawing [judgement].** ST connects pin 5 to VBUS (ESD p.11). With that link, after the cable is pulled the pull-up on D+ feeds through U17 into VBUS_AUDIO, about 2.7 V **[calc]**, and VBUS_DET lands between a valid low and a valid high. Without it, U17 still clamps D+ and D-. Fit R74 to go back to ST's circuit.

## 5. Clock plan for firmware

The amps tolerate little BCLK jitter (AMP p.7), so every audio clock should be a whole-number division.

| Clock | Setting | Result **[calc]** |
|---|---|---|
| System PLL | 12 MHz x 86 / 7 (VCO 1032 MHz) | 147.429 MHz, under the 150 MHz limit (RP p.528, p.529) |
| BCLK | / 24 | 6.143 MHz |
| FSYNC | BCLK / 128 | 47.991 kHz, 0.02% below 48 kHz |
| Mic clock | / 48 | 3.071 MHz, inside 2.9 to 3.3 MHz (MIC p.7) |

This replaces the 76.8 MHz idea in the power review, which does not divide evenly to 6.144 MHz. USB audio must run in asynchronous mode so the PC follows this rate. BCLK can not double as the mic clock at 6.144 MHz, which is why the mic has its own pin.

## 6. Firmware must

1. Keep SDZ low until AMP_PWR_OK is high, then wait 1 ms before I2C (AMP p.87).
2. Set PWR_MODE2 in both amps before playing, and PVDD_UVLO above 7.3 V (AMP p.87).
3. Give each amp its own SDOUT slots and program SDOUT_HIZ (AMP p.20).
4. Limit total power: the eFuse setting does not protect a 3 A brick.
5. Enter software shutdown before pulling SDZ low (AMP p.87).
6. Turn off the USB pull-up when VBUS_DET is low.

## 7. Checks

| Check | Result |
|---|---|
| ERC, KiCad 10.0.6 | No messages on Power, Amps, Mic or Audio USB. Main sheet: 2 errors, 101 warnings |
| The 2 errors | U1 pin 46 and +1V1 "not driven". Both were in the Raspberry Pi design |
| The 101 warnings | 99 unregistered Raspberry Pi libraries, 2 off-grid wire ends |
| Netlist against a separately typed table | 323 pins on the new sheets, U1 and the debug connectors, 216 on the power sheet: no mismatches |
| Symbols against footprints | Pin numbers match pads for all 10 project parts that have a project symbol |

**ERC and the netlist check prove the drawing matches the plan. They do not prove the circuit works.** Nothing has been simulated or built.

## 8. Open items

- **PCB not updated.** It still holds the old parts.
- **No footprint yet:** C29, C40, C41, D12, D13, FB1 to FB4, J12, J13. FB1 to FB4 and the speaker connectors need a 7 A rating.
- **LEDs:** strip type, level shifter, 330R series resistor and bulk capacitor wait for your decision. Total +5V capacitance must stay under 1000 uF.
- **Bench checks:** +20V sense at power-up, +1V8 stability, PWR_MODE2 start-up, output ringing, heat at full power, USB unplug detection.
