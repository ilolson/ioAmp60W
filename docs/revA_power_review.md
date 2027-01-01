# Rev A: steps 1 to 3 (tools, spec review, power connection table)

Status: steps 1 to 3 reviewed. Changes A, B, D, E and the 4-layer board were approved on 2026-12-29.

Approved decisions:

| # | Decision | Section |
|---|---|---|
| 1 | VBAT1S is not fed from +5V. Amps use PWR_MODE2; one DNP 0 ohm link per amp stays as the alternative | 2a, A |
| 2 | eFuse ILM: first approved as 1.5 kohm. Changed the same day to a selectable limit: 1.5k with a removable 3.01k in parallel. **Replaced on 2026-12-30 by decision 6** | 2a, B |
| 3 | Buck EN = 100k / 23.7k divider instead of a tie to VIN. **Replaced on 2026-12-30 by decision 7** | 2a, D |
| 4 | External 5V header on the load side of the 0 ohm link | 2a, E |
| 5 | 4-layer board, Raspberry Pi core area unchanged on the outer layers. Applied at layout, not in the schematic | 2f |
| 6 | 2026-12-30: ask for up to 5 A (100 W), eFuse limit 4.9 A, amp current read by the RP2354A | 2h |
| 7 | 2026-12-30: buck EN = 100k / 43k, so the board also runs from a 5 V port, without the amps | 2i |
| 8 | 2026-12-30: LED strip pads J18 on +5V_BUCK without a fuse, limited by firmware. Thermistor beside U11 | 2j |
| 9 | 2026-12-31: U12 is now TLV75533P (500 mA) and D10 is ElecSuper ESTVS2200DRVR. The first choices, TLV75733P and TI TVS2200, could only be pre-ordered at JLCPCB. Same pins and pads | 2f, 2g, 3 |


Page numbers are PDF page numbers of the files in `Datasheets/`, which is no longer kept in this repository. Short names:
PD = tps25730a.pdf, BUCK = tpsm53603.pdf, FUSE = tps25947.pdf, LDO33 = tlv755p.pdf (SBVS320D), AMP = tas2780.pdf,
TVS = ElecSuper ESTVS2200DRVR Rev 1.1, LDO18 = lp5912.pdf, USBC = usb4105.pdf (GCT drawing), SMBJ = DS_smbj22a.pdf, MIC = infineon-im72d128-datasheet-en.pdf, RP = RP-008374-DS-1-rp2350-product-brief.pdf.

Marks used below:
- **[calc]** worked out from datasheet numbers
- **[judgement]** engineering choice, not a datasheet requirement

---

## 1. Tools and files

| Item | Result |
|---|---|
| KiCad / kicad-cli | 10.0.6. Works at `/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli`, but is not on PATH |
| Python | System 3.9.6; KiCad also bundles 3.9 |
| Git baseline | Design files are already committed and unmodified (`b14c400`). Only two `.DS_Store` files differ |
| Baseline ERC (on a scratch copy) | 132 messages: 3 errors, 129 warnings. The 3 errors come from the Raspberry Pi design: the two joined output pins of U2, and two power pins with no driver |
| Baseline DRC (on a scratch copy) | 43 messages, all "library RPI_COMPILED not configured". 0 unconnected |
| Board | 2 copper layers, 1.6 mm |
| Library tables | Only `ioLogo` is registered. The part libraries in `CustomLibs` are not registered, and there is no `fp-lib-table` |

### Missing documents

| Missing | Needed for |
|---|---|
| ~~LP5912~~ | Resolved: TI datasheet added as `Datasheets/lp5912.pdf` |
| ~~USB4105~~ | Resolved: from https://gct.co/files/drawings/usb4105.pdf. Kept out of git because the drawing forbids copying |
| ~~Schottky~~ | Resolved: SS34 first (`Datasheets/ss34.pdf`), later B340A in SMA to save space |
| ~~Full RP2350 datasheet~~ | Resolved: `Datasheets/rp2350.pdf`, from Raspberry Pi |
| **SN74AHCT1G125 datasheet** | LED sheet: pinout, input thresholds |
| ~~TPS25730A register/host-interface manual~~ | Resolved: TI SPMU380 (https://www.ti.com/lit/pdf/spmu380). Registers 0x34, 0x35 and 0x40 are on p.15 to 20 |

---

## 2. Spec review

### 2a. Must be resolved before drawing

**A. +5V on VBAT1S while the amp supply is off breaks an amp absolute maximum.**
AMP p.4 limits (PVDD - VBAT1S) to -0.3 V minimum, 22 V maximum. Your design holds the eFuse off at boot, so PVDD = 0 V while VBAT1S = 5 V, which is -5 V.
The datasheet is inconsistent: p.34 and p.87 allow any supply order while SDZ is low.
*Proposal:* use PWR_MODE2 (AMP p.87), where the amp makes VBAT1S from PVDD. Do not feed it +5V; leave a DNP 0 ohm link per amp as the alternative. This also takes up to 1 W per amp off the 5V rail (AMP p.22).
*Cost:* output power and IV-sense linearity are specified only for PWR_MODE0/1 (AMP p.6, p.8), so both must be measured in PWR_MODE2. Worth asking TI.

**B. The 825 ohm current limit is too high.**
FUSE p.32: 3334 / 825 = **4.04 A**, about 81 W, on a 3 A brick. The brick would trip first. FUSE p.60 says the supply must be rated above the current limit.
It matters more here because recovery after an overvoltage or short skips the soft start and charges the output at the current limit (FUSE p.27, p.34).
*Proposal:* **1.5 kohm = 2.22 A nominal**, roughly 2.0 to 2.45 A. With 0.57 A for the 5V rail, the worst case is about 3.0 A. **[calc]**
*Updated decision (replaced, see 2h):* R42 = 1.5k only. R45 = 3.01k in parallel is a DNP option. **[calc]**, using the -11% / +9% limits in the FUSE p.9 table plus 1% resistors:

| Fitted | Resistance | Typical limit | Range |
|---|---|---|---|
| R42 + R45 (R45 added) | 1.0k | 3.33 A | 2.9 to 3.7 A |
| R42 only (default) | 1.5k | 2.2 A | 2.0 to 2.5 A |

*Cost of adding R45:* the limit goes above the brick's 3 A, against the FUSE p.60 advice, so the eFuse no longer protects the brick. An overload can make the brick shut down and reset the board.

**C. The power budget does not close at full output.** **[calc]**

| Load | Power from 20 V |
|---|---|
| Two amps at 25 W each (AMP p.6, 4 ohm, 1% THD), about 88% efficient | 57 W |
| 5V rail: 1.5 A LEDs, 0.4 A VBAT1S if fed externally, about 0.17 A logic, about 90% efficient | 11.5 W |
| **Total** | **68 W, over the 60 W available** |

With 1.5k the amps get about 44 W in, so about 39 W of combined continuous audio. With 1.0k the 60 W brick is the limit: about 44 W of audio with the LEDs at full 1.5 A, about 52 W with them off. Short peaks come from the 940 uF. Firmware must enforce the limit.

Woofer impedance does not change these resistors. The amp needs at least 3.2 ohm and 5 uH per speaker (AMP p.5), so 4 ohm and 8 ohm woofers both fit if their impedance never drops below 3.2 ohm.

**D. The "+20V" rail starts at 5 V, and the 5V buck is out of range there.**
The PD chip closes its switch on the first contract, including the implicit 5 V one (PD p.35). PD p.44 fig 9-4 shows the output stepping 5, 9, 15, 20 V. The buck needs at least VOUT + 1 V = 6 V (BUCK p.4).
*Proposal:* replace EN-to-VIN with **100k / 23.7k**, which turns on at about 6.4 V and off at about 5.9 V (BUCK p.15). The 9 V test mode still works.
*Cost:* on a 5V-only charger the board stays dark instead of booting. **Changed, see 2i.**

**E. External 5V injection must be isolated from the buck.**
The buck output may not exceed VIN + 0.3 V (BUCK p.4). Injecting 5V with no 20V breaks that and back-feeds the 20V rail.
*Proposal:* put the 0 ohm link between the buck and the header, and remove it before injecting. Print this on the silkscreen.

**F. The mic footprint is wrong.**
The library has one plated 1.16 mm hole and no solder paste on the ground ring. MIC p.12 wants a **0.8 mm sound hole**, a copper ring from 1.16 to 2.08 mm diameter, and six paste segments. As supplied, the ring gets no paste, so neither the ground joint nor the acoustic seal is reliable. I will make a corrected footprint. Pin positions are correct.

### 2b. Missing from the spec

| Item | Needed | Source |
|---|---|---|
| PD FAULT_IN, pin 18 | 10k pull-up to LDO_3V3. Low disconnects the port | PD p.5, p.32 |
| PD VIN_3V3, pin 38 | Tie to GND. Do not feed it from our +3V3, which is derived from VBUS | PD p.6, p.44 |
| PD CC1, CC2 | 330 pF each to GND. **No 5.1k** on this port, the chip has its own | PD p.10, p.15, p.45 |
| PD VBUS capacitor | 4.7 uF + 4 x 10 nF (allowed 1 to 10 uF) | PD p.10, p.45 |
| PD LDO capacitors | 10 uF on LDO_3V3, 10 uF on LDO_1V5 (allowed 4.5 to 12 uF effective) | PD p.10 |
| PD RESERVED, pins 26 and 36 | GND | PD p.5 |
| eFuse ITIMER | 2.2 nF, about 1.8 ms of blanking | FUSE p.32, p.45 |
| eFuse output | 1 uF or more, plus a Schottky to GND, at the pin | FUSE p.61, p.63 |
| Amp SDZ, both | Pulldown, so SDZ stays low until all rails are stable | AMP p.34, p.87 |
| +20V_AMP bleeder | 2.2k (0.18 W). The 940 uF otherwise stays charged after unplugging, and the eFuse limits OUT - IN to 21 V absolute, 20 V recommended | FUSE p.7, p.8 **[judgement]** |

### 2c. Your starting values, checked

| Value | Verdict |
|---|---|
| ADCIN1 = GND | OK. Minimum 5 V, I2C address 0x20 (PD p.31, p.35, p.36) |
| ADCIN2 = LDO_3V3 | OK. 20 V maximum, no auto-disable (PD p.31, p.37). A weak source still powers the board, so firmware must confirm 20 V before enabling the amps |
| ADCIN2 for 9 V | 200k to LDO_3V3, 10k to GND. Ratio 0.048, code 1 = 9 V (PD p.31, p.37) |
| ADCIN3 43k/10k, ADCIN4 200k/10k | OK. Codes 3 and 1 = 3 A operating, 3 A maximum (PD p.31, p.38). Now 10k/10k and 43k/10k, see 2h |
| PD5VMAX = pin 27 = GND | OK (PD p.4, p.5, p.37) |
| DRAIN floating | OK. Join pins 15, 30 and pad 40 to each other and to nothing else (PD p.45) |
| 47 to 100 uF on +20V | OK, but these are **effective** values after derating (PD p.10) |
| Buck 10k/2.49k, 2 x 10 uF in, 2 x 47 uF out | OK (BUCK p.12, p.20). 28 uF effective minimum, 1000 uF maximum **including the LED bulk cap** (BUCK p.4) |
| Buck DNC 4, 5; V5V not an output | OK (BUCK p.3) |
| dVdt 10 nF | OK. 0.2 V/ms, 100 ms ramp, 0.2 A inrush; worst case 0.47 A (capacitors 20 % over their value) or 275 ms **[calc]**. Use a 50 V part. Above 10 nF it needs a 100 ohm series resistor (FUSE p.8, p.11, p.30) |
| OVLO 22 to 23 V | OK with a catch: after tripping, it only releases once VIN drops about 9% (FUSE p.9). Set too low, a brick at 20.5 V could stay locked out. Proposed 470k/26.1k, 0.1%: trips at 22.4 to 23.3 V, releases at 20.4 to 21.3 V **[calc]** |
| EN from GPIO with 10k pulldown | OK. Threshold 1.2 V, pin limit 6.5 V, so never tie it to +20V (FUSE p.7, p.9) |
| TLV75533 and LP5912 never on +20V | Correct. TLV755P absolute maximum is 6 V (LDO33 p.4) |
| SMBJ22A as DNP | Harmless, but not a substitute. It clamps at 35.5 V (SMBJ p.3); the PD chip and eFuse are rated 28 V (PD p.8, FUSE p.7). D10 clamps at 28.0 V max at 40 A (TVS p.3) |

### 2d. Signals (affects later sheets)

- **IV sense at 3.072 MHz has no spare room.** 64 bits per frame is 8 slots, and two amps with 16-bit V and I use all 8 (AMP p.20). The default one-bit offset pushes the last bit past the frame, where it is cut off (AMP p.20, register 0x0D). Either set the offset to 0, or run BCLK at 6.144 MHz (supported, AMP p.29). I recommend 6.144 MHz.
- **Mic clock:** BCLK at 3.072 MHz is allowed (2.9 to 3.3 MHz) if duty is 48 to 52% and edges are 13 ns or faster (MIC p.7). At 6.144 MHz it is not. I recommend a separate synchronous 3.072 MHz GPIO, which also keeps the mic running when the amps stop.
- **Mic supply must be +3V3**, not +1V8. Its inputs may not exceed VDD + 0.3 V (MIC p.7).
- **Clock accuracy:** the amps tolerate about 0.5 to 1 ns RMS of BCLK jitter (AMP p.7), so the MCU clock should be an exact multiple. 153.6 MHz fits but is above the rated 150 MHz (RP p.3); 76.8 MHz also fits **[calc]**. Settled in revA_signal_sheets.md, section 5: 147.43 MHz.
- **Amp addresses:** ADDR shorted to GND = 0x70, 470 ohm to GND = 0x72 (AMP p.17). Those are 8-bit values, so 0x38 and 0x39 in 7-bit form.
- **I2C:** put the PD chip on the second I2C controller, so an unpowered PD chip cannot disturb the amps while injecting 5V. **[judgement]**

### 2e. Power-up order and pin states before 3.3 V

| Step | What happens | State |
|---|---|---|
| 1 | Brick attached, VBUS = 5 V | PD chip runs from VBUS. +20V follows at 5 V. Buck held off by EN (proposal D) |
| 2 | 20 V contract | +20V steps to 20 V. The buck has been on since the 5 V stage (from about 4.1 V, 4 ms soft start), so the MCU is already running |
| 3 | +5V, then +3V3 and +1V8 | MCU still in reset. Before this, eFuse EN and both SDZ are held low by resistors, so the amps are off |
| 4 | MCU boots | Confirms +20V is really 20 V (ADC divider, or PD over I2C) |
| 5 | MCU raises eFuse EN | +20V_AMP ramps in about 100 ms, up to 273 ms |
| 6 | eFuse AUXOFF goes high | Ramp finished (FUSE p.38). MCU raises SDZ, waits 1 ms, configures the amps (AMP p.87) |
| Unplug | +5V falls while +20V_AMP is still charged | MCU mutes and drops SDZ first. Bleeder empties the bulk caps |

Also at risk with 3.3 V off: the audio-USB VBUS divider can push current into an unpowered GPIO when a PC is connected. High-value resistors limit it; the allowed limit needs the full RP2350 datasheet.

### 2f. Ratings and heat

| Part | Load | Result |
|---|---|---|
| PD switch | 5 A at most (7 A rated, PD p.9) | 0.73 W at 29 mohm, about 42 C rise at 57.4 C/W (PD p.10). Fine up to about 80 C around it, but one of the hottest parts at full power. The 30.5 C/W used here before is for the other version, TPS25730AS |
| Buck | about 2.1 A (3 A rated, BUCK p.4) | About 1.2 W, about 25 C rise on 4 layers (BUCK p.24) |
| eFuse | 4.4 A in bursts, about 1.9 A nonstop (5.5 A rated, FUSE p.8) | 0.55 W in bursts, 0.1 W nonstop at 28 mohm. Far more while limiting current |
| TLV75533 | about 150 mA estimated (500 mA rated, LDO33 p.4) | 0.26 W, about 26 C rise at 100 C/W (LDO33 p.5). Keep below about 440 mA at 50 C ambient |

**Layers:** the thermal figures above assume 4-layer boards, and this board has 2. I recommend 4 layers, keeping the Raspberry Pi core area identical on the outer layers.

### 2g. Symbols and footprints

| Part | Pin numbers | Land pattern | Action |
|---|---|---|---|
| TPS25730ADREFR | Match PD p.4, p.5 | Matches PD p.62 | Pads 20-22, 23-25, 32-33 and 34-35 are merged in both, correctly. Add the solder-mask-defined openings TI shows |
| TPSM53603RDAR | Match BUCK p.3 | Matches BUCK p.33 | PGND is pads 15, 16 and 17: connect all |
| TPS259470ARPWR | Match FUSE p.5 | Matches FUSE p.73 | Pads 11-14 are the legs of pins 1, 4, 7 and 10: connect each to its partner. On this variant pin 3 = AUXOFF, pin 4 = FLT |
| TLV75533PDRVR | Match LDO33 p.3 | Matches LDO33 p.43, pads slightly larger | None |
| ESTVS2200DRVR | Match TVS p.2 and p.6 | Matches TVS p.8, pads longer towards the outside | TVS p.2 is drawn as a *bottom view*, p.6 from the top. The library is correctly not mirrored |
| TAS2780RYAR | Match AMP p.3 | Matches AMP p.96 | AMP p.3 is also a *bottom view*; library is correct. Pads 31-34 are the legs of pins 1, 9, 16 and 24. Pad 29 is 0.075 mm long, harmless |
| IM72D128V01 | Match MIC p.11 | **Wrong hole and paste** | Fix, see F |
| USBLC6-2SC6 | Match datasheet p.1 | Same pad size and pitch as p.13; rows 0.2 mm further apart | None |
| SMBJ22A | Pad 1 = cathode (library symbol) | Slightly larger than SMBJ p.7 (6.6 mm overall against 5.84 mm) | None, usable |
| USB4105-GF-A | Match USBC p.1 | Matches USBC p.1 | The locating-peg holes sit about 0.18 mm from the outer pads. Check the board maker's limit at layout; the supplied `PegClearance` version rounds those pads |
| LP5912-1.8 | Match LDO18 p.3 | Same DRV0006A package as U12 (LDO18 p.36), so the same pads are used | KiCad's stock footprint has shorter pads than TI shows, so it is not used |

**ERC warning:** nearly all custom symbols mark every pin "passive", so ERC cannot catch a power pin that is undriven or shorted to another supply. I propose making project copies with correct pin types.

### 2h. 100 W change, 2026-12-30

| Item | Now | Source |
|---|---|---|
| Charger request | R22 10k, R23 10k, R24 43k, R25 10k: codes 5 and 3 = 5 A operating, 5 A maximum. Lowest accepted power is 25 W, so a 3 A charger still gives 20 V 3 A | PD p.31, p.38 |
| eFuse limit | R42 680 ohm: 3334 / 680 = **4.9 A**, range about 4.3 to 5.4 A. J10 is rated 5 A for all its VBUS pins together, so do not go lower than 680 ohm. The eFuse does not see the buck (up to about 0.65 A), so on its own it does not keep J10 under 5 A. The firmware does: about 4.5 A in all on average, with short bass peaks above that **[calc]** | FUSE p.9, p.32 |
| R45 | Removed. In parallel it would lift the limit over 5 A. Its place is now R87 | |
| Current reading | V = I x 680 ohm x 182 uA/A = 0.124 V per amp, about +/-10 %. R87 10k and C89 100 nF filter it (1 ms). GPIO27 (ADC1) | FUSE p.34, p.35 |
| What it measures | The two amps only. The LEDs, RP2354A and mic run from the 5 V buck, which taps +20V before the eFuse | |
| Inrush | Unchanged: C37 10 nF gives 0.2 A, worst case 0.47 A or 275 ms. It does not depend on R42, so it suits a 3 A charger | FUSE p.30 |
| 20 V copper | Fine at 5 A total **[calc]**: about 50 mV and 0.2 W lost from J10 to the amps. 5 vias added at J10 and U10, now 0.84 A in the busiest one | |

With a 3 A charger the eFuse does not protect the charger: the firmware does, by reading the contract and limiting power. After a short circuit or overvoltage the eFuse restarts at its current limit instead of the slow ramp (FUSE p.34), so a 3 A charger may switch off and the board restart. Normal plug-in is not affected.

None of this has been measured.

---

### 2i. Running from 5 V, 2026-12-30

R31 is now 43k. The buck turns on at about 4.1 V and off at about 3.8 V **[calc]** (BUCK p.5, p.15).

- **+5V rail:** TI promises 5 V only from 6 V in. Below about 5.4 V the output follows the input. Typical curves: 5.0 V in gives about 4.95 V at light load and 4.8 V at 1.5 A (BUCK p.17). Enough for the 3.3 V and 1.8 V regulators and the LEDs. U18 needs 4.5 V, so LEDs may glitch on a weak port or long cable.
- **PD chip:** passes 5 V through when the source offers nothing better, because auto-disable is off (PD p.37, p.42).
- **Amps:** stay off. They need more than 7.3 V in PWR_MODE2, and the firmware waits for 18 V.
- **Weak ports:** firmware reads the port's Type-C current level and lowers the LED limit. Unknown counts as 0.5 A.
- **Side benefit:** +3V3 is up before 20 V arrives, so GPIO26 no longer sees the 20 V step while unpowered.
- **To measure:** +5V on a scope while the charger steps from 5 V to 20 V. It must stay below 5.3 V, the LEDs' limit. Expected: 5.1 to 5.2 V with usual chargers, 5.3 to 5.65 V for some 10 us at worst **[calc]**. What to do then: 4.15 in the [checklist](revA_verification_checklist.md).

### 2j. LED strip pads, 2026-12-30

J18 takes 5 V straight from U11, before R35 and R36. There is no fuse, by choice.

| Item | Value **[calc]** |
|---|---|
| Copper from U11 to the 5V pad | Good for all 3 A that U11 can give: 6 mV drop, 0.02 W |
| Path | 8 vias to a pour on the back. Busiest via 0.76 A at 3 A |
| Limit in firmware | 1.5 A for the strip. With the board LEDs, chips and idle current about 2.2 A of U11's 3 A |
| Taken from the amps at 1.5 A | About 8.5 W of charger power |

- **A short on the strip** is caught only by U11's own limit, which is above 3 A. Thin strip wires can get hot before it acts. Use 0.5 mm2 (AWG 20) or thicker, and keep them short.
- **Firmware does not measure this current.** It adds it up from the colours sent, at 20 mA per colour per LED. It assumes WS2812B-type LEDs and the right LED count: LEDs beyond the count stay dark.
- **Weak 5 V ports:** the board's own LEDs come first, the strip gets what is left. On basic USB (0.5 A) it stays dark.
- **Heat:** the strip is dimmed when TH1 passes 75 C and is dark at 95 C.
- **To measure:** strip current at full brightness, and TH1 against a thermometer on U11.

## 3. Power section, pin by pin

Reference designators are provisional. "GND" is the main ground plane.
`VBUS_PWR` is the power port. The old `VBUS` net (audio USB) will be renamed `VBUS_AUDIO` and removed from the old regulator U2.

### J10: power USB-C, USB4105-GF-A (USBC p.1)

| Pin | Name | Net |
|---|---|---|
| A4_B9, B4_A9 | VBUS | VBUS_PWR |
| A1_B12, B1_A12 | GND | GND |
| A5 | CC1 | PD_CC1 |
| B5 | CC2 | PD_CC2 |
| A6, A7, B6, B7 | D+/D- | No connect |
| A8, B8 | SBU | No connect |
| SH1 to SH4 | Shell | GND **[judgement]** |

### VBUS_PWR protection

| Part | Pin | Net | Source |
|---|---|---|---|
| D10 ESTVS2200DRVR | 1, 2, 3, 7 (pad) | GND | TVS p.2, p.6 |
| | 4, 5, 6 | VBUS_PWR | TVS p.2, p.6 |
| D11 SMBJ22A, **DNP** | 1 (K) | VBUS_PWR | library symbol |
| | 2 (A) | GND | library symbol |
| D12 B340A (40 V, 3 A, DS30891 p.1) | K | VBUS_PWR | PD p.40 |
| | A | GND | PD p.40 |

### U10: TPS25730ADREFR

| Pin | Name | Net / parts | Source (PD) |
|---|---|---|---|
| 1 | LDO_3V3 | PD_LDO_3V3; 10 uF to GND. PD chip loads only, 5 mA max | p.6, p.9, p.10 |
| 2 | ADCIN1 | GND | p.31, p.36 |
| 3 | ADCIN2 | 0 ohm to PD_LDO_3V3; lower pad DNP. For 9 V: 200k upper, 10k lower | p.31, p.37 |
| 4 | LDO_1V5 | 10 uF to GND, nothing else | p.6, p.10 |
| 5 | ADCIN3 | R22 10k to PD_LDO_3V3, R23 10k to GND (code 5) | p.31, p.38 |
| 6 | CAP_MIS | Test point, 10k to PD_LDO_3V3 | p.5 |
| 7 | ADCIN4 | R24 43k to PD_LDO_3V3, R25 10k to GND (code 3) | p.31, p.38 |
| 8 | I2Ct_SDA | PD_SDA, to MCU. 3.3k to +3V3 | p.5, p.45 |
| 9 | I2Ct_SCL | PD_SCL, to MCU. 3.3k to +3V3 | p.5, p.45 |
| 10 | DBG_ACC | No connect (open-drain output) | p.5 |
| 11, 12, 14, 16, 17, 31 | GND | GND | p.5 |
| 13 | PLUG_FLIP | No connect (open-drain output) | p.5 |
| 15, 30, 40 (pad) | DRAIN | PD_DRAIN: joined together, connected to **nothing else** | p.4, p.6, p.45 |
| 18 | FAULT_IN | 10k to PD_LDO_3V3, test point | p.5 |
| 19 | SINK_EN | No connect (open-drain output) | p.5 |
| 20 (= 20, 21, 22) | PPHV | +20V | p.6 |
| 23 (= 23, 24, 25) | VBUS_IN | VBUS_PWR | p.6 |
| 26, 36 | RESERVED | GND | p.5 |
| 27 | PD5VMAX | GND | p.5, p.37 |
| 28 | CC1 | PD_CC1; 330 pF to GND | p.5, p.45 |
| 29 | CC2 | PD_CC2; 330 pF to GND | p.5, p.45 |
| 32 (= 32, 33) | VBUS | VBUS_PWR; 4.7 uF 50 V + 4 x 10 nF 50 V to GND | p.6, p.10, p.45 |
| 34 (= 34, 35) | GND | GND | p.5 |
| 37 | PLUG_EVENT | No connect (open-drain output) | p.6 |
| 38 | VIN_3V3 | GND | p.6 |
| 39 (pad) | GND | GND, with thermal vias | p.4, p.62 |

### +20V capacitance budget **[calc]**

| Part | Nominal | Low estimate | High estimate |
|---|---|---|---|
| Bulk polymer or electrolytic, 35 V | 56 uF | 44.8 | 67.2 |
| Buck input, 2 x 10 uF 50 V X7R | 20 uF | 9 (assumed DC-bias loss) | 22 |
| eFuse input, 1 uF + 100 nF, 50 V | 1.1 uF | 0.5 | 1.2 |
| **Total (allowed 47 to 100)** | **77 uF** | **54** | **90** |

The bulk part also covers the 47 uF non-ceramic input TI suggests for the buck (BUCK p.13). Recheck the low estimate once real capacitor part numbers are chosen.

### U11: TPSM53603RDAR

| Pin | Name | Net / parts | Source (BUCK) |
|---|---|---|---|
| 1, 14 | VIN | +20V; one 10 uF 50 V at each pin | p.3, p.13 |
| 2 | EN | BUCK_EN: R30 100k to +20V, R31 43k to BUCK_AGND | p.3, p.15 |
| 3, 10, 11 | NC | GND | p.3 |
| 4 | DNC | **Isolated pad. No net, no copper, not joined to pin 5** | p.3 |
| 5 | DNC | **Isolated pad. No net, no copper, not joined to pin 4** | p.3 |
| 6 | PGOOD | 100k to BUCK_V5V, test point. Not to +3V3: PGOOD may not exceed VIN + 0.3 V | p.3, p.4, p.20 |
| 7, 8 | VOUT | +5V_BUCK; 2 x 47 uF 10 V to GND | p.3, p.20 |
| 9 | FB | 10k to +5V_BUCK, 2.49k to BUCK_AGND | p.3, p.12 |
| 12 | AGND | BUCK_AGND, joined to GND at one point (net tie) | p.3, p.23 |
| 13 | V5V | BUCK_V5V: PGOOD pull-up only. **Not the +5V rail** | p.3 |
| 15, 16, 17 | PGND | GND, with thermal vias | p.3, p.33 |

### +5V distribution

| Part | From | To | Note |
|---|---|---|---|
| R_LINK5 (0 ohm, rated for 3 A) | +5V_BUCK | +5V | Remove before injecting 5V |
| J11 pin 1, **DNP** | +5V | | External 5V input for bench testing, load side of the link. Not fitted by default |
| J11 pin 2, **DNP** | GND | | |
| R_LINKLED (0 ohm or fuse) | +5V | +5V_LED | Separate LED feed. Total +5V capacitance 1000 uF max |
| Two 0 ohm links, **DNP** | +5V | VBAT1S_L, VBAT1S_R | Only if you reject proposal A. On the amp sheet |

### U12: TLV75533PDRVR

| Pin | Name | Net / parts | Source (LDO33) |
|---|---|---|---|
| 1 | OUT | +3V3; existing Raspberry Pi 10 uF (allowed 1 to 200 uF) | p.3, p.4 |
| 2, 5 | NC | GND (no internal connection; helps heat) | p.3 |
| 3 | GND | GND | p.3 |
| 4 | EN | +5V | p.3, p.4 |
| 6 | IN | +5V; 10 uF to GND | p.3, p.4 |
| 7 (pad) | GND | GND, with thermal vias | p.3 |

### U13: LP5912-1.8DRVR

| Pin | Name | Net / parts | Source (LDO18) |
|---|---|---|---|
| 1 | OUT | +1V8; 1 uF to GND (C43) | p.3, p.7 |
| 2 | NC | GND (open or ground allowed) | p.3 |
| 3 | PG | PG_1V8: 100k to +3V3, test point | p.3, p.18 |
| 4 | EN | +5V (allowed up to VIN) | p.3, p.4 |
| 5 | GND | GND | p.3 |
| 6 | IN | +5V; 10 uF to GND (C42). Recommended maximum 6.5 V, absolute maximum 7 V | p.3, p.4, p.21 |
| 7 (pad) | EP | GND, with thermal vias | p.3 |

**Settled on the amp sheet with 1 ohm in each AVDD feed (revA_signal_sheets.md, section 2).** The limit: total +1V8 capacitance must be 0.7 to 10 uF (LDO18 p.7). TI asks for 4.7 uF on each amp's AVDD (AMP p.82), so two amps plus C43 is 10.4 uF nominal, just over. The amps' IOVDD capacitors do not count here if IOVDD runs from +3V3, which the 3.3 V MCU signals need anyway (AMP p.4, p.5).

### U14: TPS259470ARPWR

| Pin | Name | Net / parts | Source (FUSE) |
|---|---|---|---|
| 1, 11 | EN/UVLO | AMP_PWR_EN, from MCU; 10k to GND | p.5, p.42 |
| 2 | OVLO | 470k 0.1% to +20V, 26.1k 0.1% to GND | p.5, p.26 |
| 3 | AUXOFF | AMP_PWR_OK, to MCU; 10k to +3V3 | p.5, p.38 |
| 4, 12 | FLT | AMP_PWR_FLT_N, to MCU; 10k to +3V3 | p.5, p.38 |
| 5 | IN | +20V; 1 uF 50 V + 100 nF 50 V at the pin | p.5, p.61, p.62 |
| 6 | OUT | +20V_EFUSE; 1 uF 50 V + B340A D13 (K to OUT, A to GND) | p.5, p.61, p.63 |
| 7, 13 | DVDT | 10 nF 50 V to GND | p.5, p.8, p.30 |
| 8 | GND | GND | p.5, p.63 |
| 9 | ILM | R42 680 ohm 1% to GND. R87 10k at the pin feeds AMP_ISNS (GPIO27), C89 100 nF on its far side. Stray capacitance at the pin must stay under 50 pF | p.6, p.32, p.34, p.35 |
| 10, 14 | ITIMER | 2.2 nF to GND | p.6, p.32 |

### +20V_AMP

| Part | From | To | Note |
|---|---|---|---|
| R_LINKAMP (0 ohm, rated for 3 A) | +20V_EFUSE | +20V_AMP | Debug and current measurement |
| 2 x 470 uF 35 V | +20V_AMP | GND | Behind the eFuse, so outside the 100 uF limit |
| 2.2k, 1206 | +20V_AMP | GND | Bleeder |
| 22 uF + 100 nF per amp, 30 V or higher | PVDD | GND | At each amp, on the amp sheet (AMP p.81, p.82) |

### Sensing and test points

| Item | Connection |
|---|---|
| +20V sense | R69 150k and R70 10k to GPIO26 on the main sheet (revA_signal_sheets.md, section 1) |
| Test points | VBUS_PWR, +20V, +5V_BUCK, +5V, +3V3, +1V8, +20V_EFUSE, +20V_AMP, PD_LDO_3V3, PGOOD, CAP_MIS, FAULT_IN, AMP_PWR_EN, AMP_PWR_OK, AMP_PWR_FLT_N, PD_SDA, PD_SCL, and at least 4 GND |

---

## 4. Step 4: power sheet as drawn

File: `ioAmp60W/power.kicad_sch`, sheet "Power". Parts come from `CustomLibs/ioAmp60W.kicad_sym` (real pin types) and `CustomLibs/ioAmp60W.pretty` (pads copied unchanged from the supplied libraries).

| Item | State |
|---|---|
| Drawn | D10, D11 (DNP), D12, D13, J10, U10, U11, U12, U13, U14, J11 (DNP), all their passives, 22 test points |
| Parts chosen later | C29, C40, C41, D12, D13: see section 6 of revA_signal_sheets.md. D12 and D13 are now B340A in SMA |
| Main sheet | U2 (NCP1117) removed, replaced by U12. `VBUS` renamed `VBUS_AUDIO`; it now reaches only J1 and C1. C5 stays as the +3V3 output capacitor |
| PCB | First layout done, see [revA_layout.md](revA_layout.md) |

ERC, KiCad 10.0.6, 1 Jan 2027: 115 messages, 2 errors. **The power sheet has none.**

| Error | Cause |
|---|---|
| U1 pin 46 and +1V1 (#PWR16) not driven | Already in the Raspberry Pi design |

The 113 warnings are all on the main sheet: 111 unregistered Raspberry Pi libraries, 2 off-grid wire ends.
Netlist compared with the tables in section 3: 218 pins checked, 0 mismatches.

Choices to confirm:
- The 0 ohm links R35, R36 and R43 are 1206 metal jumpers rated 70 A (C2988666). Small passives are 0603.
- VOUT pin 8 of U11 is typed passive, because two joined power outputs would raise a false ERC warning.
- The MCU reads the amp current at U14 pin 9 through R87 and C89 on GPIO27, added on 30 Dec 2026 (section 2h).

---

## What this review does not prove

No circuit has been simulated or built. The inrush, thermal and power-budget numbers are hand calculations. Values that need bench checks: current limit and ITIMER with music, behaviour in PWR_MODE2, capacitor derating, and the 5 V to 20 V transition with your actual brick.
