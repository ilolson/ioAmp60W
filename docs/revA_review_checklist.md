# Rev A: independent board review checklist

> **History, do not use its values.** It describes the board before the changes of 29 and 30 Dec 2026. Since then the eFuse limit, charger request, DRC results, order files and test pad numbers have all changed. Current values: [revA_power_review.md](revA_power_review.md), [revA_signal_sheets.md](revA_signal_sheets.md) and [revA_layout.md](revA_layout.md).

You are reviewing a PCB you did not design. Assume it has mistakes and find them. Don't edit anything in the project.

The designer wrote this version of the checklist, so its expected values are **claims to disprove, not evidence**. If the list itself is wrong or misses something, say so.

## How to report

For each item give:

- **Result:** PASS, FAIL or CAN'T VERIFY
- **Evidence:** net, pin, coordinates, datasheet file and page
- **Severity:** kills board / degrades / cosmetic

Rules:

- Read the actual KiCad files and PDFs. Never use memory for pinouts. "Looks fine" is not evidence.
- The files in `docs/` are the designer's own notes. Use them to learn the intent, never as proof. Measure first, then compare.
- Items marked **[firmware]** or **[bench]** can't pass from the files alone. Check the hardware part, then report the rest as CAN'T VERIFY and say what to test.
- A deliberate choice (next section) is not a FAIL just for being unusual, and not a PASS just for being deliberate. Judge what it causes.

## What to review

| Item | Where |
|---|---|
| Design | `ioAmp60W/`: main sheet plus power, amps, mic, usb, leds. KiCad 10.0.6. KiCad files last changed in commit `13ad690` |
| Original Raspberry Pi board | `git show b14c400:ioAmp60W/ioAmp60W.kicad_pcb`. It is a 2-layer board |
| Intent | `docs/revA_power_review.md`, `docs/revA_signal_sheets.md`, `docs/revA_layout.md` |
| Datasheets | `Datasheets/`. `usb4105.pdf` is there but not in git |
| Not in `Datasheets/` | U18 SN74AHCT125, WS2812B-2020, B340A, all capacitors, 0R links, J12/J13, J4/J15, SW1/SW2, X1, L1. Get the maker's PDF, or answer CAN'T VERIFY |
| Do not review | `ioAmp60W.zip`, `ioAmp60W-backups/`, or any copy in the Trash |

- Work on a copy in a temporary folder. Opening or saving the project in KiCad can rewrite its files.
- Board coordinates: the top left corner is at (100, 80) mm in KiCad. The board is 93.3 x 44.4 mm.
- Layers: F.Cu parts and pours, In1 ground, In2 split power areas, B.Cu ground fill, signals and some power. All parts are on the top.
- Fabrication: JLCPCB, 4 layers, 1.6 mm, stackup JLC04161H-7628 (https://jlcpcb.com/impedance).

## Deliberate choices

| Choice | What to judge |
|---|---|
| U10 DRAIN (pins 15, 30, pad 40) has its own copper on F.Cu and B.Cu, joined by 6 vias | It must touch nothing else on any layer |
| Amps run in PWR_MODE2, so R48 and R55 (+5V to VBAT1S) are not fitted | Whether this is allowed, and what it costs. Output power and IV sense are not specified in this mode |
| eFuse limit is 3.33 A typical (R42 1.5k with R45 3.01k), above the 3 A brick | What happens on overload. Removing R45 gives 2.2 A |
| FB1 to FB4 are 0R links, not ferrites. C55, C56, C68, C69 are not fitted | Whether switching noise is acceptable without a filter |
| R74 not fitted, so U17 pin 5 has only C73, unlike ST's drawing | Whether D+ and D- are still protected |
| U17's two channels are swapped between D+ and D- | That D+ still reaches D+ at U1 |
| 1R (R49, R56) in each amp's AVDD feed, because +1V8 has 10.4 uF nominal against a 10 uF limit | LP5912 stability |
| +3V3, not +1V8, on both amps' IOVDD | Pin limits |
| Pi core turned 180 degrees as one block, now over a ground plane 0.21 mm away | Item 8 |
| Lower mounting holes sit above the LED rows, not in the corners | Item 25 |
| D11, J11, R21 also not fitted | Item 27 |

---

## A. Kills the board

**1. Symbols and footprints.** For every IC, connector, diode, mic, crystal and LED: symbol pin numbers against datasheet and footprint pads, pin 1 orientation, not mirrored.
- The TAS2780 (p.3) and TVS2200 (p.3) pinouts are drawn as bottom views. Check for mirroring with extra care.
- Merged or split pads: U10 (20-22, 23-25, 32-33, 34-35), U14 (11-14), U15/U16 (31-34).
- Pins typed "passive" hide faults from ERC. List every IC supply, ground or output pin typed that way. U11 pin 8 is one, on purpose.

**2. TPS25730A (U10).**
- DRAIN pins 15, 30 and pad 40 are joined together and isolated from every other net on all four layers, including where the 6 vias pass In1 and In2.
- ADCIN1 to ADCIN4 (R20 to R25, R21 not fitted) give 20 V and 3 A. PD5VMAX, pin 27, is grounded.
- CC1 and CC2 have 330 pF and no 5.1k. VIN_3V3, pin 38, is grounded.

**3. +20V reaches only parts rated for it.** List every pin and its absolute maximum on **each** of VBUS_PWR, +20V, +20V_EFUSE and +20V_AMP. Compare with the worst case: a 21 V brick, the overvoltage trip point, and TVS2200 clamping.

**4. TPSM53603 (U11).**
- DNC pads 4 and 5 are isolated, also from each other.
- FB (R32, R33) gives 5 V.
- There is no separate UVLO pin. EN (R30, R31) sets it. Work out on and off thresholds with tolerance.
- BUCK_AGND meets GND only at NT1.

**5. Polarity.** D10, D11 (if fitted later), D12, D13, C29, C40, C41, C76, all 36 LEDs. Check net, pad and printed mark against the real part.

**6. Capacitance and eFuse (U14).**
- +20V before the eFuse (C29, C30, C31, C35, C36) is 47 to 100 uF **after** DC bias and tolerance. VBUS_PWR (C20 to C24) is a separate 1 to 10 uF limit.
- Work out dVdt (C37), ILM (R42 and R45, with R45 fitted and removed), ITIMER (C38) and OVLO (R37, R38) with tolerance. A brick slightly above 20 V must not stay locked out.
- Startup heating against the SOA curve, charging C40 + C41 (940 uF) plus 88 uF at the amps. Include a restart after a fault, which may skip the slow ramp.

**7. eFuse and both amps stay off** during boot, reset and with a blank MCU.
- Pull-downs: R39 (AMP_PWR_EN), R53 and R60 (SDZ), all 10k. Check them against the threshold and leakage of each pin.
- RP2350 leakage erratum (rp2350.pdf p.1359): on stepping A2 a pin can leak about 120 uA and needs 8.2k or less to hold low. These are 10k. Check which pins and states are affected and whether the order requires A3 or later.

**8. Raspberry Pi core.** Compare U1, L1, X1 and their capacitors and tracks with the original, relative to U1 after undoing the 180 degree turn. Report every difference, including crystal distance.
- Expected: only C16 moved, by 0.01 mm. The flash chip and its parts were removed on purpose.
- The original had 2 layers. Check whether ground 0.21 mm under L1, VREG_LX and the crystal changes the crystal load or goes against Raspberry Pi's guidance.

**9. Connections.** No shorts, no unrouted nets, no isolated copper that should be connected. Refill the zones in your copy before checking.

**9a. New: power pins.** Every supply and ground pin of every IC is on the right net. Every unconnected pin is allowed to float.

## B. Power-up and odd cases

**10. Laptop in J17, brick unplugged.** Work out the current into every unpowered pin.
- VBUS_DET through R75 and R76 into U1 GPIO19 with +3V3 off.
- D+ and D- through U17, R7 and R8 into U1.
- C73 on U17 pin 5, with R74 not fitted.
- Then the reverse: brick on, laptop unplugged. VBUS_AUDIO must fall low enough to be detected.

**11. External 5 V on J11, no 20 V.** J11 is not fitted by default. The instructions are to remove R35 first.
- Backfeed with R35 removed.
- What happens if someone forgets and leaves R35 in. Is there a warning on the board?
- PD_SDA and PD_SCL pull-ups (R27, R28) into the unpowered U10. AMP_PWR_EN high with U14 unpowered.

**12. Odd supplies.**
- 5 V charger: the buck should run and the board start, with the amps off (R31 43k since 30 Dec 2026).
- 9 V test mode: which resistors change (R20, R21), and whether the buck starts.
- Charger that offers less than 20 V: ADCIN2 does not disable the output. What stops the amps from being enabled? **[firmware]**
- The 5 to 20 V step: V20_SENSE into GPIO26 while +3V3 is still rising.
- Brick unplugged at full volume: C40 and C41 stay charged. Check reverse voltage and current across U14, amp shutdown order, and discharge time through R44.

**13. TAS2780 supply sequencing.** Check every order the hardware allows against the absolute maximums (p.4) as well as the sequencing text (p.34, p.87). Repeat with R48 and R55 fitted.

**14. Blank chip.** BOOTSEL (SW1, R6), reset (SW2, R4) and SWD (J4, R77, R78) work with no firmware. The flash is inside the RP2354A. Check J4 and J15 pin order against Raspberry Pi's debug connector specification.

**14a. New: LEDs at power-up.** U18 and the LEDs share +5V_LED. Check that U18 inputs (R84 to R86) stay low and nothing drives an unpowered LED or U18.

## C. Audio and noise

**15. TAS2780 (U15, U16).**
- Every supply pin is fed and decoupled close by. Give the distances. VBAT1S has only its capacitors because R48 and R55 are not fitted; confirm that is right for PWR_MODE2.
- Addresses: U15 ADDR to GND, U16 through 470R. They must differ. State the 7-bit values.
- Sense lines (R50, R51, R57, R58) connect on the speaker side of FB1 to FB4.
- FB1 to FB4 are 0R links, so C55, C56, C68 and C69 must be not fitted in the schematic, board and BOM. FAIL if any is fitted while the links are 0R.
- IV sense in separate time slots **[firmware]**. Check from the files that both amps' slots fit at the planned BCLK, and that a shared SDOUT can't be damaged if both drive it.

**16. Speaker polarity.** OUT_P reaches pin 1 of J12 and J13, and OUT_N reaches pin 2. Both terminals should match: minus at the top, plus at the bottom. Check the printed key on the front (TOP -, BOT +) and the labels on the back against copper.

**17. Return paths and noise.**
- In1 has no tracks and no slots, including lines of via holes that merge into a slot.
- B.Cu signals run next to In2, which is **split into power areas**. The designer knows some cross the gaps. List each crossing by net and coordinates, worst first. Start with TDM_BCLK, TDM_FSYNC, TDM_SDIN, TDM_SDOUT, MIC_CLK, MIC_DATA and the +1V8 run along y = 115.9.
- Give the distance from each switching source (amp OUT_P and OUT_N pours, VREG_LX, U11, LED data) to the mic (117.2, 112.2), the crystal (146.0, 94.2) and the USB pair. U11's inductor is inside the module.

**18. Mic (MK1).** It is a bottom-port part, so **sound enters from the back of the board** through the hole at (117.2, 112.88).
- The hole is drilled through, 0.8 mm, unplated, with no copper or mask over it on either side.
- The ground ring, mask and paste match the datasheet (p.12) and paste can't enter the hole.
- Hole-to-copper gap against JLCPCB's limit. The designer's figure is 0.18 mm.
- Nothing on the back blocks the hole. Note what the enclosure must provide.

**19. LED return current.** The ground plane is shared by design, so judge how much, not whether. Estimate where up to about 1.3 A of switched LED current flows from D14-D49 and C76 back to U11, and how much crosses the ground near the mic and amps.

## D. Current and heat

**20. Copper and vias.** At 5 A peaks for VBUS_PWR, +20V, +20V_EFUSE, +20V_AMP and speaker outputs, and at rated load for +5V and +5V_LED. Include ground returns.
- Report the narrowest width **along the whole path**, on every layer, with coordinates. Include places where via holes cut into a pour.
- Give the via count at each layer change and the temperature rise. The inner layers are 0.0152 mm copper, not 0.035 mm.
- Start with U15 and U16 pin 28 (PVDD): the pad is 0.2 mm wide.

**21. Heat.** Vias and copper under U10, U11, U12, U13, U14, U15 and U16. Estimate temperatures at full power with all LEDs on. Say which ambient temperature and thermal figures you used.

**22. Capacitors.** Capacitance after DC bias, and voltage rating, for every ceramic on the 20 V and 5 V nets. Most have **no part number**, so give the size, dielectric and rating each one must have. Check U11's output and the 22 uF amp capacitors against datasheet minimums.

## E. Building it

**23. ERC and DRC.** Run both on your copy, twice: with the project's rules and with JLCPCB's current 4-layer limits. State the limits you used and their source.
- Paste every error in full and the warning counts by type. Save the complete raw reports.
- No exclusions are stored. List the checks the project ignores and say whether any hides a problem.
- Expected with project rules: 10 DRC errors, 50 DRC warnings and 2 ERC errors. Explain any other count.
- The 10 are inside supplied footprints: 8 at the J10 and J17 peg holes (0.175 and 0.21 mm), 2 between U10 pads (0.10 mm, one of them 20 V to ground). Decide whether JLCPCB can make each, and whether 0.10 mm is enough at 20 V.

**24. Courtyards.** Overlaps on the front, especially around C29, C40, C41 and C76. Footprints with a missing courtyard are not reported by the project's rules, so list them. C40 and C41 are 10 mm wide and 16 mm tall.

**25. Mechanical.**
- J10 and J17 position against the left edge, from the maker's drawing. Room for two plugs side by side, 12.6 mm apart.
- J12 and J13: wires enter from the right edge and the screws can be reached. The designer could not open the Phoenix PDF.
- Mounting holes are 2.75 mm. Check the screw size, and that screw heads clear parts and copper.

**26. USB pair.** Width, gap, length match, vias and ground underneath, for JLC04161H-7628. Use JLCPCB's impedance calculator. Designer's claims: 0.24 mm lines, 0.16 mm gap, about 88 ohm, 45.1 and 45.3 mm, no vias. Check the short sections at J17, U17, R7 and R8 too.

**27. BOM and placement.** **Neither file exists yet.** Generate both from your copy.
- Most resistors and ceramic capacitors have only a value. List every part without an exact part number.
- Every chosen part number matches its footprint and is in stock at JLCPCB/LCSC.
- Not fitted: C55, C56, C68, C69, D11, J11, R21, R48, R55, R74. They must match between schematic, board and generated files.
- FB1 to FB4, R35, R36 and R43 must be metal links rated for the current, not ordinary 0R resistors.
- U1 must be RP2354A stepping A3 or later.
- Rotation in the placement file against JLCPCB's preview, especially ICs, diodes, LEDs and C29/C76. CAN'T VERIFY until uploaded.

**28. Test points.** Every rail and key signal has one that a probe can reach. The board prints **numbers**, not names. The names are the TP values in the schematic.
- Confirm each printed number is beside the right pad.
- Known gap: TP16, 25, 32, 43, 46 and 47 have no printed number.
- List any rail with no test point.

**29. New: firmware safety.** List every case where a firmware mistake can damage hardware or shut the brick down, such as wrong amp power mode, enabling the amps below 20 V, too much total power, or all LEDs on. Say what hardware protection remains.

---

## Finish with

1. The top 5 most likely reasons this board fails.
2. Everything to measure or check by eye, split into **before ordering**, **before first power** and **at first power-up**.
3. A safe first power-up order for this board: which links to remove, supply current limits, and the expected voltage at each test point.
4. Every CAN'T VERIFY, and what is needed to settle it.
