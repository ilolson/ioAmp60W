# ioAmp60W rev A: second independent board review

> **History, do not use its values.** Since this review the eFuse limit went from 2.2 to 4.9 A (R42 is 680 ohm, R45 is gone), the board asks for up to 5 A, and LED strip pads, volume buttons and a thermistor were added. Current values: [revA_power_review.md](revA_power_review.md), [revA_signal_sheets.md](revA_signal_sheets.md) and [revA_layout.md](revA_layout.md).

You are reviewing a PCB you did not design. Assume it has mistakes and find them. This is the last check before it is ordered from JLCPCB, assembled.

Don't edit anything in the project. Report only. Don't commit or push.

The board has been reviewed once already. The same AI agent that did that review then edited the schematics and the board, and wrote this prompt. **Nobody independent has checked those edits.** Every value here is a **claim to disprove, not evidence**. If this prompt is wrong or misses something, say so.

## How to report

For each item give:

- **Result:** PASS, FAIL or CAN'T VERIFY
- **Evidence:** net, pin, coordinates, datasheet file and page
- **Severity:** kills board / degrades / cosmetic

Rules:

- Read the actual KiCad files and PDFs. Never use memory for pinouts. "Looks fine" is not evidence.
- Measure first, then compare with the claim. If they differ, give both numbers.
- The files in `docs/` are the designer's notes. Use them for intent, never as proof.
- Items marked **[firmware]** or **[bench]** can't pass from the files alone. Check the hardware part, report the rest as CAN'T VERIFY and say what to test.
- A deliberate choice is not a FAIL just for being unusual, and not a PASS just for being deliberate. Judge what it causes.
- Mark calculations as calculations, with the assumptions used.

## What to review

| Item | Where |
|---|---|
| Design now | `ioAmp60W/`: main sheet plus power, amps, mic, usb, leds. KiCad 10.0.6. Most edits are in commit `08a166c`. A later one-label fix put back TP42's printed number |
| Design before the edits | Commit `bef8439` |
| Original Raspberry Pi board | `git show b14c400:ioAmp60W/ioAmp60W.kicad_pcb`. It is a 2-layer board |
| Intent | `docs/revA_power_review.md`, `docs/revA_signal_sheets.md`, `docs/revA_layout.md` |
| First review's checklist | `docs/revA_review_checklist.md`. It describes the board **before** the edits, so several of its values are out of date |
| Datasheets | `Datasheets/`. `usb4105.pdf` is there but not in git |
| Not in `Datasheets/` | U18, the LEDs, B340A, all capacitors, 0R links, J4/J15, J12/J13, SW1/SW2, X1, L1. Get the maker's PDF, or answer CAN'T VERIFY |
| Do not review | `ioAmp60W.zip`, `ioAmp60W-backups/`, or any copy in the Trash |

- Work on a copy in a temporary folder. Opening or saving the project in KiCad can rewrite its files.
- `Datasheets/tps25730a.pdf` covers the A version of U10. The fitted part is TPS25730**A**DREFR. Don't confuse it with TPS25730**D**REFR.
- The top left corner of the board is at (100, 80) mm in KiCad. The board is 93.3 x 44.4 mm.
- Layers: F.Cu parts and pours, In1 ground, In2 split power areas, B.Cu ground fill, signals and some power. All parts are on the top.
- Fabrication: JLCPCB, 4 layers, 1.6 mm, stackup JLC04161H-7628.

## Deliberate choices

| Choice | What to judge |
|---|---|
| U10 DRAIN (pins 15, 30, pad 40) has its own copper on F.Cu and B.Cu, joined by 6 vias | It must touch nothing else on any layer |
| Amps run in PWR_MODE2, so R48 and R55 (+5V to VBAT1S) are not fitted | Whether this is allowed and what it costs. The first review says fitting them breaks an absolute maximum |
| R45 not fitted, so the eFuse limit is about 2.2 A | Whether a 3 A brick is now protected, including the buck, which draws from +20V before the eFuse. Whether about 44 W for the amps is enough |
| FB1 to FB4 are 0R metal links. C55, C56, C68, C69 are not fitted | Whether switching noise is acceptable without a filter |
| R74 not fitted, so U17 pin 5 has only C73 | Whether D+ and D- are still protected |
| U17's two channels are swapped between D+ and D- | That D+ still reaches D+ at U1 |
| 1R (R49, R56) in each amp's AVDD feed | LP5912 stability |
| Both amps' IOVDD on +3V3 | Pin limits |
| Pi core turned 180 degrees as one block | Item 9 |
| Lower mounting holes sit above the LED rows | Item 21 |

**Not fitted:** C55, C56, C68, C69, D11, J11, R21, R45, R48, R55, R74.

---

## A. The edits since the first review (start here)

Compare `bef8439` with the current files and list **every** difference in parts, nets, copper, pads and fields. Flag any that is not described below.

**1. Nothing broke.** Claim: all 856 schematic pins keep the same nets, with 0 unrouted and 0 differences between schematic and board. Prove it with your own netlist comparison.

**2. Regulator cut-out.** A keep-out was added on In1, In2 and B.Cu under L1 (144.0, 113.8) and VREG_LX, and the zones were refilled.
- Compare its shape with rp2350.pdf figure 27, allowing for the 180 degree turn.
- Does the regulator's ground current still have a short path back to U1? Are C6 and C7's ground vias still joined to solid In1 ground?
- Is In1 still unbroken under the USB pair at y = 115.4 and 115.8?

**3. Rerouted signals.** AMP_IRQ_N, GPIO28 and GPIO29 now run around L1 on B.Cu, down to about y = 115.45.
- Check spacing to each other and to +1V8 at y = 115.9.
- List any new crossing of an In2 gap, and what the tracks pass under near the USB pair.

**4. USB ports moved.** J10 is now at (102.6, 91.275) and J17 at (102.6, 104.125), so they are 12.85 mm apart.
- Check every track and via that was shifted with them, including PD_CC1, PD_CC2, the J17 to U17 pair and VBUS_AUDIO.
- J10 is now very close to MH1, and J17 to MH4 and TP47. Check screw heads and plug shells, not only courtyards.
- Check the board-edge distance against the maker's drawing.

**5. Trimmed pads.** Check each against its datasheet land pattern for solder joint strength, mask and paste.
- J10 and J17: pads A1_B12, B1_A12, A4_B9 and B4_A9 were shortened by 0.08 mm at the peg-hole end. The mask openings are separate shapes and were **not** changed.
- U10: pads 20/23 now have a 0.20 mm gap and 32/34 a 0.15 mm gap. Openings are still pad-sized, not mask-defined as TI draws them. A bridge at 32/34 shorts VBUS to ground, and one at 20/23 bypasses the PD switch.
- MK1: the ground ring was narrowed to clear the hole by about 0.2 mm. The ring must still seal.
- The same changes were made in `CustomLibs/ioAmp60W.pretty`. Check the library and board agree.

**6. C20** changed from 0805 to 1206 at (119.4, 83.4). Check its pads, nets, and clearance to C22 and C29.

**7. Silkscreen.**
- Number labels 4, 11, 13, 14, 48, 51, 52 were moved and 46 was added. Check that each sits by the right pad.
- TP42's number was deleted by mistake and then put back at (114.83, 107.15), joined to its pad by a leader line. Check it, and look for any leader line that points at nothing.
- TP15, 16, 25, 32, 43 and 47 have no number. TP15's was removed because it sat closer to TP42. A map was printed on the back near (143, 90 to 97). Check that map pad by pad.
- "REMOVE R35" is printed only on the back, not beside J11.

**8. Part numbers.** Every fitted part has an `LCSC` field and an `MPN` field, on the symbol and on the footprint.
- For **every** line, open the JLCPCB or LCSC listing and confirm that number, maker part, value, tolerance, voltage, dielectric, package and footprint all agree. Don't trust the `MPN` text.
- Symbol and footprint fields must match, with no leftover `lcsc_pn` field on a placed part that conflicts.
- Give stock, whether it is a Basic or Extended part, and whether it needs Standard assembly. The LEDs are claimed to be Standard only.
- Check these hardest:

| Part | Number | Why |
|---|---|---|
| U1 RP2354A | C41378174 | The old number was for the RP2350A, which has no flash. Stepping A3 or later is needed |
| U10 TPS25730ADREFR | C55128590 | Near-identical part numbers exist |
| U15, U16 TAS2780RYAR | C5214951 | Only about 50 in stock, 2 per board |
| C29 EEHZK1V560P | C542445 | New choice on a 6.3 x 7.7 footprint. Check pads, polarity and ripple |
| FB1 to FB4, R35, R36, R43 HoLLR1206 0R | C2988666 | Must be a metal link rated for the current |
| D14 to D49 WS2812B-2020-V6 | C52917434 | Newer version. Check pinout, pads, current and data timing |
| J12, J13 Phoenix 1715721 | C480516 | Hole size and wire direction |
| R31, R33, R37, R38 | as in the fields | They set the 5 V rail and the overvoltage trip |

---

## B. Kills the board

**9. Raspberry Pi core.** Compare U1, L1, X1 and their parts and tracks with the original board after undoing the turn. Report every difference, and the effect of the ground plane on the crystal load.

**10. Symbols and footprints.** For every IC, connector, diode, mic, crystal and LED: symbol pins against datasheet and pads, pin 1, not mirrored. The TAS2780 and TVS2200 pinouts are drawn as bottom views. Check merged or split pads on U10, U14, U15 and U16. The first review never checked X1, L1, SW1 or SW2 against maker drawings.

**11. Power pins.** Every supply and ground pin is on the right net, and every unconnected pin may float. List IC power pins typed "passive", because ERC ignores them.

**12. Power input and buck.**
- U10: DRAIN isolated on all four layers, ADCIN1 to ADCIN4 give 20 V and 3 A, CC1 and CC2 have 330 pF and no 5.1k.
- U11: output voltage, on and off thresholds with tolerance, DNC pads 4 and 5 isolated, BUCK_AGND meets GND only at NT1.
- Compare every pin on VBUS_PWR, +20V, +20V_EFUSE and +20V_AMP with its absolute maximum at 21 V, at the overvoltage trip, and during TVS2200 clamping.

**13. eFuse (U14).** Recalculate with the real parts and R45 off:
- Current limit range, ramp time, fault timer, overvoltage trip and release, and MOSFET heating at startup and at a restart that skips the ramp.
- Can the ramp still charge C40 + C41 (940 uF) without tripping the lower limit?
- +20V capacitance before the eFuse stays within 47 to 100 uF, and VBUS_PWR within 1 to 10 uF, after DC bias, tolerance and temperature.

**14. Polarity.** D10, D11, D12, D13, C29, C40, C41, C76 and all 36 LEDs: net, pad and printed mark against the real part.

**15. Amps stay off** during boot, reset and with a blank chip. Check R39, R53 and R60 against thresholds and the RP2350 leakage erratum.

## C. Odd cases, audio and noise

**16. Odd supplies.** Work out the current into unpowered pins and what protects the board for: laptop only, brick only, 5 V on J11 with and without R35, a 5 V charger, a charger below 20 V **[firmware]**, and unplugging at full volume.

**17. Amps (U15, U16).** Decoupling distances, supply sequencing, different I2C addresses, sense lines on the speaker side of the links, and shared SDOUT. Speaker polarity on J12 and J13 must match both printed labels.

**18. Return paths and noise.** In1 is unbroken apart from the new cut-out. List every signal that crosses an In2 gap, worst first. Give distances from the amp outputs, VREG_LX, U11 and LED data to the mic, the crystal and the USB pair.

**19. Mic (MK1).** Sound enters from the back through the hole at (117.2, 112.88). Check the hole, ring, mask and paste against the datasheet, and that nothing blocks it.

## D. Current, heat and building it

**20. Copper, vias and heat.**
- Narrowest width along each whole power path, with coordinates. Start with +20V_AMP and the 0.2 mm wide PVDD pad on U15 and U16.
- The first review asked for more vias at (172.3, 88.3), (172.3, 106.0), (175.2, 88.95) and (175.2, 106.65). None were added, because its script found no room. Decide whether that matters.
- Temperatures at the new 2.2 A limit with all LEDs on. The first review found the amps would shut down at 25 W continuous.

**21. Mechanical.** Connector positions, mounting holes and screw heads, room for two USB-C plugs, wire entry on J12 and J13, and the height of C40 and C41.

**22. USB pair.** Width, gap, length match and ground underneath. Claim: about 90 to 93 ohm. Use JLCPCB's own calculator, which the first review did not.

**23. ERC and DRC.** Run both on your copy, with the project's rules and with JLCPCB's current 4-layer limits. State the limits and their source.
- Claims: 2 ERC errors (`power_pin_not_driven`), 100 ERC warnings, 0 DRC errors, 50 DRC warnings, 0 errors with JLCPCB's limits. Explain any other count.
- Run DRC on the saved zone fill and again after refilling.
- List the checks the project ignores and say whether any hides a problem.
- Printed text is 0.8 mm tall, below JLCPCB's listed 1.0 mm. Say which labels may be unreadable.

**24. BOM and CPL.** Generate both from your copy.
- Claims: 217 fitted parts, 68 BOM lines, 217 placements, none without a number.
- Not-fitted parts must be absent from both files.
- List which parts are through-hole, and whether JLCPCB will fit them or they must be soldered by hand.
- Check rotations against each part's orientation on its JLCPCB reel. Otherwise answer CAN'T VERIFY until uploaded, and list the parts to check in the preview: ICs, diodes, LEDs, C29 and C76.

**25. Test points and firmware.** List rails with no test point. List every firmware mistake that could damage hardware, and what protection remains.

---

## Finish with

1. A verdict: **order**, **order after these fixes**, or **don't order**.
2. Every problem introduced by the edits in section A, separate from older ones.
3. The top 5 most likely reasons this board fails.
4. What to check **before ordering**, **before first power** and **at first power-up**.
5. A safe first power-up order: links to remove, supply current limits, and the expected voltage at each test point.
6. Every CAN'T VERIFY, and what would settle it.
