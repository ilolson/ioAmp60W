# Rev A: amps, MCU, microphones, audio USB and LEDs

Page numbers are PDF pages. AMP = tas2780.pdf, RP = rp2350.pdf, MIC = infineon-im72d128-datasheet-en.pdf, ESD = DS_usblc6-2.pdf, LDO18 = lp5912.pdf, USBC = usb4105.pdf, SHIFT = TI SN74AHCT125 datasheet SCLS264R (https://www.ti.com/lit/ds/symlink/sn74ahct125.pdf), LED = Worldsemi WS2812B-2020 V1.3 (https://cdn-shop.adafruit.com/product-files/4684/4684_WS2812B-2020_V1.3_EN.pdf), LED6 = the V6 version that is ordered, C52917434 (https://datasheet.lcsc.com/datasheet/pdf/8c7f104c99e52e4adb687ae84e594e95.pdf). **[calc]** marks a hand calculation, **[judgement]** a choice no datasheet settles.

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
| 7 | 10 | LED_DATA4 | U18, then the LED strip pads J18 |
| 8, 9 | 12, 13 | AMP_SDA, AMP_SCL | Amps (I2C0) |
| 10, 11 | 14, 15 | PD_SDA, PD_SCL | TPS25730A (I2C1) |
| 12 | 16 | AMP2_SDZ | Amp 2 shutdown, active low |
| 13, 14, 15 | 17, 18, 19 | LED_DATA1, LED_DATA2, LED_DATA3 | U18, then the three LED lines |
| 16, 17, 18 | 27, 28, 29 | AMP_PWR_EN, AMP_PWR_OK, AMP_PWR_FLT_N | eFuse U14 |
| 19 | 31 | VBUS_DET | Audio USB detect (also the pin's USB VBUS DET function) |
| 20 | 32 | MIC_CLK_MCU, then R68 33R, MIC_CLK | MK1 |
| 21 | 33 | MIC_DATA | MK1 through R71 |
| 22, 23, 24 | 34, 35, 36 | BMIC_SCK, BMIC_WS, BMIC_SD | Backup I2S mic header J14 |
| 25 | 37 | AMP_IRQ_N | Both amps, open drain |
| 26 (ADC0) | 40 | V20_SENSE | +20V divider |
| 27 (ADC1) | 41 | AMP_ISNS | Amp current from eFuse U14 through R87 |
| 28 (ADC2) | 42 | BUCK_TEMP | Thermistor TH1 beside U11 |
| 29 (ADC3) | 43 | BTN_ADC | Volume buttons SW3 and SW4 |

No pin is spare. GPIO 22 to 24 only reach the backup mic header, so they are free on a board that never uses it.

### Changes to the main sheet

| Item | Change |
|---|---|
| U3, R1, R9, R10 | Removed. The RP2354A has its flash inside (RP p.1328) |
| C2 | Kept. Place at U1 pin 54: that pin now also feeds the flash (RP p.1329) |
| QSPI pins 55 to 59 | Marked unconnected. Keep them without tracks (RP p.1329) |
| BOOTSEL | Unchanged: QSPI_SS, R6 1k, SW1, GND |
| J2, J3 (36-pin headers) | Removed: they would hang stubs on every audio clock. J15 (serial) replaces them. J16 (spare GPIO) was replaced by the volume buttons on 30 Dec 2026 |
| J1, C1 | Removed with the micro-USB port. J17 and C74 replace them |
| Core regulator, L1, crystal, decoupling | Same connections and values as before: 128 pins compared. Only the two SWD lines at J4 changed, through R77 and R78. Since 31 Dec 2026 C10 at U1 pin 23 is 4.7 uF instead of 100 nF, as RP p.401 and p.413 ask and as on the Pico 2 |

### Debug connectors

Both match the Raspberry Pi Debug Probe: horizontal JST-SH, SM03B-SRSS-TB, straight-through 3-pin cable. Source: Raspberry Pi 3-pin Debug Connector Specification, RP-003139-SP (https://datasheets.raspberrypi.com/debug/debug-connector-specification.pdf), p.1 to p.4.

| Pin | J4 (SWD, probe port D) | J15 (UART, probe port U) |
|---|---|---|
| 1 | SWCLK, R77, TP49 | UART_RX, into this board, R79, TP51 |
| 2 | GND | GND |
| 3 | SWD, R78, TP50 | UART_TX, out of this board, R80, TP52 |

- R77 to R80 are 100R, 2 to 4 mm from J4 and J15 and 20 to 28 mm from U1. The spec wants them at the chip (p.2), but these signals are slow. The test points are on the connector side, with TP53 as ground.
- Print "SWD" and "UART" beside the connectors: the two plugs are identical (spec p.4).
- The probe does not power the board.
- J15 uses `CustomLibs/ioAmp60W.pretty/SM03B-SRSS-TB`, the same pads as J4 already has on the board.
- J11 (5 V input) and J14 (backup mic) stay 2.54 mm. Both are DNP: holes on the board, header not fitted.

### +20V sense

R69 150k and R70 10k divide by 16: 20 V reads 1.25 V. C70 1 uF filters it (about 9 ms). GPIO26 is not a 5 V tolerant pin, and may only see 0.5 V while +3V3 is off (RP p.1336). The ratio keeps it below that up to 8 V. Since R31 became 43k the buck starts at the 5 V stage, so +3V3 is up before the step to 20 V. Confirm this at first power-up.

### Volume buttons

R91 10k pulls BTN_ADC up to +3V3. SW3 (VOL -) pulls it down through R92 43k, SW4 (VOL +) through R93 10k. C91 100 nF smooths it.

| Pressed | Share of 3.3 V **[calc]** |
|---|---|
| None | 1.00 |
| VOL - | 0.81 |
| VOL + | 0.50 |
| Both (mute) | 0.45 |

With 1 % resistors at their worst, all four stay clear of the firmware's borders at 0.905, 0.656 and 0.474 (checked in `firmware/tests`). The ADC runs from the same 3.3 V, so the rail's tolerance does not matter.

### Thermistor

TH1 is a Murata NCP15XH103F03RC: 10k 1 % at 25 C, B 3434 K from 25 to 85 C, 0402 (LCSC C77131). R90 10k pulls BUCK_TEMP up to +3V3, C90 100 nF smooths it. About 2 C of error in all **[calc]**. It reads the board about 7 mm from the middle of U11, so U11 itself is hotter.

### Chip version

Order RP2354A stepping **A3 or later**. On A2, a floating input can leak about 120 uA and sit near 2.2 V (RP p.1359); with the AUDIO cable out only R76 pulls VBUS_DET down, too weakly to overcome that. Fixed in A3 (RP p.1350).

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

The footprint was redrawn from MIC p.12: 0.8 mm unplated hole, ground ring 1.16 to 2.08 mm, six paste segments. On the board the ring starts at 1.20 mm, so the gap from hole edge to copper is 0.20 mm, exactly JLCPCB's limit.

J14 (backup I2S mic): 1 +3V3, 2 GND, 3 SCK, 4 WS, 5 SD, 6 GND (L/R select). Module pin orders differ.

## 4. Audio USB

| Part | Connection | Source |
|---|---|---|
| J17 A5, B5 | 5.1k 1% to GND each | Your spec |
| J17 D+ | U17 pin 3, out on 4, then R7 (27R) at U1 | ESD p.1, RP p.17 |
| J17 D- | U17 pin 1, out on 6, then R8 (27R) at U1. U17's two channels are identical, so they were swapped to route D+ and D- without crossing | ESD p.1, RP p.17 |
| VBUS_AUDIO | C74 1 uF, divider, TP45 only. Not joined to any board rail | Your spec |
| R75 10k, R76 15k | 5.5 V gives 3.30 V, below the 3.63 V limit with the board off. 4.4 V gives 2.6 V, and still 2.26 V against the chip's own pull-down. A high needs 2.0 V **[calc]** | RP p.1336 to p.1338 |
| U17 pin 5 | 100 nF to GND. 0R link R74 to VBUS_AUDIO **not fitted** | See below |

**Keep R75 and R76 this low.** After a reset the chip's own pull-down on GPIO19 is on (RP p.716), 36k at the strongest (RP p.1338). With 100k and 150k, used until 31 Dec 2026, the pin got only 1.1 to 2.0 V, so the board might never have noticed the computer. The divider takes 0.2 mA from the computer's port.

**R74 differs from ST's drawing [judgement].** ST connects pin 5 to VBUS (ESD p.11). With that link, after the cable is pulled the pull-up on D+ feeds through U17 into VBUS_AUDIO, about 2.5 V **[calc]**, and VBUS_DET lands between a valid low and a valid high. Without it, U17 still clamps D+ and D-. Fit R74 to go back to ST's circuit.

## 5. LEDs

36 x WS2812B-2020 on the board, in three lines of 12, on sheet "LEDs".

| Line | GPIO | Shifter gate (in, out) | Series resistor | LEDs | 100 nF |
|---|---|---|---|---|---|
| 1 | 13 | 1 (pin 2, 3) | R81 330R | D14 to D25 | C77 to C80 |
| 2 | 14 | 2 (pin 5, 6) | R82 330R | D26 to D37 | C81 to C84 |
| 3 | 15 | 3 (pin 9, 8) | R83 330R | D38 to D49 | C85 to C88 |
| Strip | 7 | 4 (pin 12, 11) | R88 330R | J18, off the board | - |

- **U18, SN74AHCT125RGYR:** pinout SHIFT p.3, p.4. Reads a high from 2.0 V (p.5), so 3.3 V logic drives it. All enables are grounded. Gate 4 drives the strip. It runs from +5V_LED, so it can not drive unpowered LEDs. R84 to R86 and R89 (10k) hold its inputs low until the MCU is running.
- **LED pins:** 1 DO, 2 GND, 3 DI, 4 VDD (LED p.2).
- **Current:** 12 mA per colour (LED p.1, p.3). All 36 at full white: 1.30 A, plus up to 22 mA idle, inside the 1.5 A budget. That is about 6.6 W of heat on the board, so limit brightness in firmware **[calc]**.
- **Strip pads J18:** 2.5 x 3 mm on the back, 3.5 mm apart, for a JST SM pigtail. See section 2j of revA_power_review.md for the current. If R35 is removed the pads have no 5 V but DATA still runs, so type `strip 0` or leave the strip unplugged.
- **Capacitors:** one 100 nF per three LEDs, at the middle LED (C77 at D15, C78 at D18, and so on). Worldsemi says none are needed (LED p.5); they are there to contain switching noise near the mic and amps. One 100 uF bulk capacitor, C76, where +5V_LED reaches the LEDs **[judgement]**.
- **+5V capacitance:** about 215 uF nominal in total, limit 1000 uF (tpsm53603.pdf p.4) **[calc]**. The strip counts too: do not add the 1000 uF capacitor that many strip guides suggest. 470 uF is the most.
- **Data timing:** 0 = high for 220 to 380 ns, 1 = high for 580 ns to 1 us, low for 580 ns to 1 us, reset over 280 us, whole bit at least 1.25 us (LED6 p.5), green first (LED p.4). The firmware sends 1.30 us bits.
- **U18 footprint:** supplied pads kept. The centre paste is split into four 0.92 mm squares as in TI's drawing (RGY0014B, 4223385, p.3).
- **Assembly:** the LEDs are moisture level 5a. Solder within 24 hours of opening the bag, or bake first (LED p.7, p.8).

## 6. Parts chosen

Every fitted part has its LCSC/JLCPCB number in the `LCSC` field and its maker number in `MPN`, on the symbol and on the board footprint. Numbers were checked against JLCPCB listings on 2026-12-30, and all 63 again on 2026-12-31. Stock changes, so check it again when ordering.

| Parts | Part | Footprint | Basis |
|---|---|---|---|
| C29 | KEMET A768EB566M1VLAS042, 56 uF 35 V polymer, 42 mohm, 1175 mA ripple | SMD can 6.3 x 5.7 mm, on the 6.3 x 7.7 footprint (same pads as KEMET recommends) | JLCPCB listing C1517632. Replaces Panasonic EEHZK1V560P (C542445), which has no JLCPCB footprint or preview. Keeps +20V inside 47 to 100 uF |
| C40, C41 | Panasonic EEU-FR1V471, 470 uF 35 V, 1.79 A ripple | Through-hole, 10 mm, 5 mm lead spacing | Panasonic FR datasheet p.1, p.5. 16 mm tall, 17.5 mm at most |
| C76 | Nichicon UUD1C101MCL1GS, 100 uF 16 V | SMD can 6.3 x 5.8 mm | Nichicon CAT.8100M p.2 |
| D12, D13 | Diodes Incorporated B340A-13-F, 3 A 40 V, 80 A surge | SMA | DS30891 p.1, p.2, pads p.5 (https://www.diodes.com/assets/Datasheets/ds30891.pdf). Replaces the SMC SS34 to save space. An SS34 in SMA also fits |
| FB1 to FB4, R35, R36, R43 | Milliohm HoLLR1206-1W-0R-1%, 0R metal, 70 A | 1206 | Maker's datasheet p.2, p.3. Replaces KOA TLRZ2BTTD, which had no stock. Do not swap in an ordinary 1206 0R. At FB1 to FB4 a 1206 ferrite fits later, but the 120 ohm ones found are rated 6 A and TI lists 7 A (AMP p.82) |
| J12, J13 | Phoenix Contact 1715721, 5.08 mm screw terminal | 2 pins, 1.3 mm holes | JLCPCB listing C480516 (17.5 A) |
| U12 | TI TLV75533PDRVR, 3.3 V, 500 mA | WSON-6, 2 x 2 mm | TI SBVS320D p.3 to p.5 (https://www.ti.com/lit/ds/symlink/tlv755p.pdf). Replaces TLV75733PDRVR (1 A), which could only be pre-ordered on 31 Dec 2026. Same pins. The board needs about 150 mA **[calc]** |
| D10 | ElecSuper ESTVS2200DRVR, for 22 V, clamps at 28.6 V at most at 70 A | DFN-6, 2 x 2 mm | Maker's datasheet Rev 1.1 p.2, p.3, p.6. Replaces TI TVS2200DRVR, same reason. Same pins |
| SW1 to SW4 | SHOU HAN TS3425BA, 2.5 mm tall, 50 mA 12 V | 4.2 x 3.2 mm, 4 pads | Maker's drawing. Replaces Würth 434133025816, same reason. Legs 1 and 2 are joined inside, and 3 and 4, as before |

Test points are 1.0 mm pads. To keep the number of part types down, every 10k and 100k on the added sheets is 1%, and every 0603 1 uF is a 50 V part.

## 7. Clock plan for firmware

The amps tolerate little BCLK jitter (AMP p.7), so every audio clock should be a whole-number division.

| Clock | Setting | Result **[calc]** |
|---|---|---|
| System PLL | 12 MHz x 86 / 7 (VCO 1032 MHz) | 147.429 MHz, under the 150 MHz limit (RP p.528, p.529) |
| BCLK | / 24 | 6.143 MHz |
| FSYNC | BCLK / 128 | 47.991 kHz, 0.02% below 48 kHz |
| Mic clock | / 48 | 3.071 MHz, inside 2.9 to 3.3 MHz (MIC p.7) |

This replaces the 76.8 MHz idea in the power review, which does not divide evenly to 6.144 MHz. USB audio must run in asynchronous mode so the PC follows this rate. BCLK can not double as the mic clock at 6.144 MHz, which is why the mic has its own pin.

## 8. Firmware must

1. Keep SDZ low until AMP_PWR_OK is high, then wait 1 ms before I2C (AMP p.87).
2. Set PWR_MODE2 in both amps before playing, and PVDD_UVLO above 7.3 V (AMP p.87).
3. Give each amp its own SDOUT slots and program SDOUT_HIZ (AMP p.20).
4. Read the charger contract and limit total power to it: the eFuse setting (4.9 A) does not protect a smaller charger or the 5 A connector. GPIO27 reads the amp current, 0.124 V per amp.
5. Enter software shutdown before pulling SDZ low (AMP p.87).
6. Turn off the USB pull-up when VBUS_DET is low.
7. Limit LED brightness, on the board and on the strip: neither has a current limit of its own. Strip 1.5 A at most, and all of +5V 3 A. On a 5 V port without a PD contract, stay inside the Type-C current level (TPS25730A register 0x40, bits 3-2).
8. Turn off the chip's own pull-down on GPIO19 (VBUS_DET). With today's R75 and R76 it also works without this.
9. Treat AMP_PWR_FLT_N as a fault only after about 50 ms low. Shorter lows come from current flowing back from C40 and C41 (tps25947.pdf p.38). AMP_PWR_OK stays high then (p.39).

## 9. Checks

| Check | Result |
|---|---|
| ERC, KiCad 10.0.6 | No messages on Power, Amps, Mic, Audio USB or LEDs. Main sheet: 2 errors, 113 warnings |
| The 2 errors | U1 pin 46 and +1V1 "not driven". Both were in the Raspberry Pi design |
| The 113 warnings | 111 unregistered Raspberry Pi libraries, 2 off-grid wire ends |
| Netlist against a separately typed table | 529 pins on the new sheets, U1 and the debug connectors, 216 on the power sheet: no mismatches |
| Symbols against footprints | Pin numbers match pads for all 11 project parts that have a project symbol, and for every stock footprint added with the LED sheet |

**ERC and the netlist check prove the drawing matches the plan. They do not prove the circuit works.** Nothing has been simulated or built.

## 10. Open items

- **PCB:** first layout done, see [revA_layout.md](revA_layout.md).
- **Before ordering:** confirm stock. C40/C41 and J12/J13 agree with the makers' datasheets.
- **Bench checks:** +20V sense at power-up, +1V8 stability, PWR_MODE2 start-up, output ringing, heat at full power and with all LEDs on, USB unplug detection.
