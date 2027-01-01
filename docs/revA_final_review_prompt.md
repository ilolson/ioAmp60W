# ioAmp60W rev A: final independent review before ordering

You are reviewing a board you did not design. It is about to be ordered from JLCPCB, fully assembled, and has never been built. Assume it has at least one mistake that stops it from working, and find it.

Earlier reviews were done by the same AI agent that also edited the design. Its results, in `docs/` and in the commit messages, are **claims to disprove, not evidence**. So is everything in this prompt. If the prompt is wrong or misses something, say so.

The review has to answer four questions:

1. Is every pin of every part connected to the right thing, for what that pin does?
2. Does the PCB match the schematic, and is every footprint right for the real part?
3. Will JLCPCB place every part the right way round?
4. Will it power up, boot, load firmware and do everything the README promises?

## Rules

- **Report only.** Don't edit, commit or push anything in the project. Work on a copy in a temporary folder, because KiCad can rewrite files just by opening them.
- **Datasheets, not memory.** Take every pin function, limit and threshold from the maker's PDF for the exact part number ordered, and give file and page.
- **Derive first, compare second.** Work out each answer from the KiCad files and datasheets before you open the notes in `docs/`. Then compare, and report every difference.
- **Look at the drawings.** Pinout and package figures often don't survive text extraction. Render those pages as images. Note whether each view is from the top or the bottom.
- **Distrust your own scripts.** If a check finds nothing, prove it can find something: feed it a known mistake on a copy.
- **No shortcuts.** Don't sample. Every pin and every part gets a row. If you run out of room, say exactly what you didn't check.
- A deliberate choice isn't a fail for being unusual, or a pass for being deliberate. Judge what it causes.
- You may download datasheets from the makers or LCSC. Don't upload project files anywhere.

For each finding give:

| Field | Content |
|---|---|
| Result | PASS, FAIL or CAN'T VERIFY |
| Evidence | Part, pin, net, coordinates, and datasheet page |
| Severity | Kills board / loses a function / degrades / cosmetic |
| Certainty | Measured in the files, calculated, or judgement |
| Fix | The smallest change that solves it |

Before you report a FAIL, try to prove yourself wrong: reread the datasheet page and recheck the net.

## Where things are

| Item | Where |
|---|---|
| Design | `ioAmp60W/`: main sheet `ioAmp60W.kicad_sch` plus `power`, `amps`, `mic`, `usb`, `leds`. Board `ioAmp60W.kicad_pcb`. KiCad 10.0.6 |
| Order files | `ioAmp60W/jlcpcb/production_files/`: BOM, CPL and Gerber zip |
| Rotation rules | `ioAmp60W/jlcpcb/project.db` (SQLite), made by the Bouni KiCad JLCPCB tools plugin |
| Firmware | `firmware/`. Pin map in `src/board.h`, power sequence in `src/power_fsm.c`, amp setup in `src/tas2780.c` |
| What it should do | `README.md` and `firmware/README.md` |
| Notes, for comparing only | `docs/`. `revA_review_checklist.md` and `revA_second_review_prompt.md` are history with outdated values |
| Datasheets | `~/Desktop/Datasheets/`. Missing there: U18, LEDs, B340A, L1, X1, capacitors, 0R links, switches, J4/J15, J12/J13, TH1. Download them. Check that each PDF there is for the part actually fitted: `ss34.pdf` and `DS_smbj22a.pdf` may not be |
| Original microcontroller layout | Raspberry Pi's RP2350A design: `git show b14c400:ioAmp60W/ioAmp60W.kicad_pcb` (2 layers) |
| KiCad command line, Mac | `/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli`. Its Python has `pcbnew` |

- Ignore `ioAmp60W-backups/`.
- The top left corner of the board is at (100, 80) mm in KiCad. CPL position = KiCad position minus (100, 80), with Y negated.
- All parts are on the top. J18 is on the back. J19 and J20 are on both sides.
- Bare pads: J18, J19, J20. Meant to be not fitted: C55, C56, C68, C69, D11, J11, J14, R21, R48, R55, R74.

---

## 1. Schematic: every pin

Export the netlist and make one table per part, **one row per physical pin**, for all ICs, connectors, diodes, the mic, the crystal, L1, the switches and the LEDs:

`pin | name in datasheet | function | net | connected to | what the datasheet requires | result`

For each pin check:

- **Number and name:** the symbol's pin number has the same function in the datasheet for the ordered package.
- **Function:** the net fits what the pin does, including direction. No two outputs drive each other, and no input floats unless the datasheet allows it.
- **Level:** high and low thresholds work between the two parts, at the supply each one really has.
- **Limits:** absolute maximum at normal voltage, at the overvoltage trip point, and during plug-in and unplug transients.
- **Required parts:** every capacitor, resistor and pull-up the datasheet asks for, with its value, voltage rating and position. Include DC bias loss for ceramics.
- **Unconnected and "DNC" pins:** treated as the datasheet says. Same for exposed pads.
- **Pin types:** list supply pins drawn as "passive", because ERC ignores those.

Then check what is set by resistors, and recalculate each with tolerances: U10 voltage and current request, U11 output voltage and on/off thresholds, U14 current limit, ramp time, fault timer and overvoltage trip, the +20V divider, the current monitor, the volume button ladder, the thermistor divider, and the I2C addresses and pull-ups.

Check that net names spelled alike on different sheets really join, and that similar names don't join by accident.

## 2. Microcontroller pins against the firmware

One row per GPIO: `GPIO | package pin | net | part at the other end | use in firmware | does that GPIO have this hardware function | state at reset | safe at reset`.

- Check the function select table, the PIO limits (consecutive pins, side-set), ADC channels and I2C instance and pins.
- Compare direction, active level and pull-ups with `board.h`, the `.pio` files and the init code.
- Include RUN, QSPI_SS, SWCLK, SWDIO, USB, crystal, and every supply and regulator pin.
- Take the RP2350 errata into account, above all the input leakage one. Name the chip stepping it depends on.

## 3. Will it boot and work

Trace each case step by step. For every step give the net, voltage, time and the part that decides it. Calculate; don't describe.

| # | Case |
|---|---|
| 3.1 | 20 V charger plugged in, **blank chip**. Which rails come up, in what order, and does anything that must wait for firmware turn on by itself? |
| 3.2 | First firmware load: hold BOOT, press RESET, computer on the AUDIO port. Is there a working path to USB boot mode while the board is powered only through POWER? Does loading through SWD work too? |
| 3.3 | Normal start with firmware: core regulator, crystal, reset release, flash, USB, reading the PD contract, eFuse on, amp setup, sound |
| 3.4 | 5 V only on POWER, and a charger without 20 V |
| 3.5 | AUDIO connected with no power on POWER: what current flows into unpowered pins? |
| 3.6 | RESET pressed, firmware crash or watchdog while playing at full power |
| 3.7 | Power pulled at full volume, then plugged in again quickly |
| 3.8 | Chargers of 45, 60 and 100 W, with 3 A and 5 A cables |

Look hardest for these:

- **Deadlocks:** something that needs a rail which only comes up after that thing works.
- **Inrush:** whether U10 and U14 can charge the capacitors behind them without tripping, including the two large ones, hot and at the tolerance limits. Compare total capacitance on each regulator output with its limit.
- **Sequencing:** the amps' supplies, shutdown pins and clocks in the order TAS2780 needs.
- **Registers:** compare every TAS2780 and TPS25730A register the firmware writes or reads with the datasheet: address, page, bit position and meaning.
- **Clocks:** BCLK, FSYNC and mic clock within each part's limits, and the TDM slots and edges matching on both sides.

Then go through every function the README and `firmware/README.md` promise: left and right sound, polarity, volume buttons, mute, microphone, on-board LEDs, LED strip, current and voltage readings, temperature limit, fault handling, SWD and UART. For each, follow the whole chain from pin to pin and say whether it works.

Run `firmware/tests/run.sh` and a clean build on your copy. Passing tests don't prove that the register addresses or pins are right.

## 4. PCB

- **Same as the schematic:** DRC with schematic parity and zone refill, and your own netlist comparison that doesn't use KiCad's parity check.
- **Footprints:** for every part, compare pad numbers, size, pitch and pin 1 with the maker's drawing for that exact package. Rule out mirrored footprints. Check merged and split pads on U10, U11, U14, U15 and U16, and paste and mask openings on exposed pads.
- **Polarity:** the net on each pad, the printed mark and the real part's marking for D10, D12, D13, C29, C40, C41, C76, all LEDs and L1.
- **Power paths:** narrowest copper and number of vias from J10 to each amp and each speaker terminal, with the current and temperature rise. Check both speaker outputs at peak current.
- **Datasheet layout rules:** decoupling distance, hot loops, sense points, thermal vias, isolated pads (U10 DRAIN, U11 DNC), and where BUCK_AGND meets GND.
- **Microcontroller core:** compare with Raspberry Pi's layout, allowing for the 180 degree turn and 4 layers.
- **Return paths:** every fast signal or switching node that crosses a gap in the plane beside it. USB pair width, gap, length and impedance for stackup JLC04161H-7628.
- **Mic:** sound hole, ground ring, mask, and nothing blocking it at the back.
- **Mechanical:** both USB plugs side by side, screw heads, wire entry, buttons, height of the tall capacitors, and whether C40 and C41 fit beside each other.
- **JLCPCB limits:** read them from their website on the day, put them in custom rules and run DRC. Say where each limit came from.
- **Ground strap pads J19 and J20:** added last. Check their net, spacing to speaker and 20 V copper, and that they are in no placement file.
- **Labels:** each test point number sits beside its own pad. Connector labels match the real pins, above all the speaker, strip and debug ones.

## 5. Part rotations and order files

Start from the **CPL file that will be uploaded**, not from the KiCad angles and not from `docs/revA_rotations.md`.

1. For each part with a direction or more than two pads, get JLCPCB's own footprint (EasyEDA) for the exact `LCSC` number in the BOM.
2. Turn and shift it by the CPL values, and lay it over the board's pads. Compare **pad numbers and positions**, not just the outline.
3. Report: `ref | LCSC | CPL angle | CPL position | pin 1 on board | pin 1 as placed | largest pad offset | result`.
4. For two-pad polarized parts, also check the polarity mark in JLCPCB's drawing. Its pad 1 isn't always plus or cathode.
5. Cover U1, U10 to U18, D10, D12 to D49, C29, C40, C41, C76, L1, MK1, X1, SW1 to SW4, J4, J10, J12, J13, J15 and J17. Check that all 36 LEDs agree.
6. Pad numbers can't show a reversed J12 or J13. Check the side the wires enter.
7. Turn one part the wrong way on your copy and show that your method catches it.

Then check:

- **Gerbers:** export them fresh from your copy and compare copper, mask, paste, silkscreen, outline and drills with the zip.
- **BOM:** open the listing for **every** LCSC number. Part number, value, tolerance, voltage, dielectric and package must match the schematic and footprint. Watch for near-identical part numbers.
- **BOM and CPL agree** with each other and with the schematic. Parts that aren't fitted are in neither.
- **Stock** for each line, which parts are through-hole, and who solders those.
- **RP2354A stepping:** what is known about the one JLCPCB ships.

How parts sit in JLCPCB's reels can't be seen from the files. Mark that CAN'T VERIFY and list what to look at in the preview.

---

## 6. Claims to compare with, after your own work

Don't read this table until sections 1 to 5 are done.

| Claim | Value |
|---|---|
| DRC with project rules | 0 errors, 62 warnings, 0 unconnected, 0 differences from the schematic |
| DRC with JLCPCB's limits | 0 errors |
| ERC | 2 errors (`power_pin_not_driven` on U1 pin 46 and +1V1), 113 warnings |
| Firmware | 269 checks, 0 failed, 0 build warnings |
| Order files | 63 BOM lines, 228 parts, Gerbers the same as the board |
| PD request | 20 V, 5 A |
| eFuse limit | 4.9 A typical, 4.3 to 5.4 A |
| 5 V rail | 5.016 V typical |
| Steady output | About 16 to 18 W per channel, limited by heat |
| CPL angles | C29 90, D14 to D49 0, D10 90, U17 270, L1 0, J12 and J13 270 |

**Known and accepted.** Raise these only if you find a reason they cause harm:

- R42 is 680 ohm, below the 750 ohm of TI's UL listing for U14.
- C40 and C41 could touch if both are at their largest size.
- L1's pads are Raspberry Pi's, smaller than Abracon suggests.
- There is no filter on the speaker outputs. FB1 to FB4 are 0 ohm links.
- The LED strip pads have no fuse. The firmware limits the current.
- 34 printed labels are under JLCPCB's 1.0 mm text height.
- A note on the amps sheet still names an older KOA part for FB1 to FB4. The BOM part is C2988666.

## 7. Finish with

1. **Verdict:** order, order after these fixes, or don't order.
2. **All FAILs,** worst first, each with its fix.
3. **Differences** from the claims above and from `docs/`.
4. **Everything you couldn't verify,** and what would settle it.
5. **What you didn't check,** if anything.
6. **The five most likely reasons** this board would not work on first power-up, even if all checks passed.
7. **What to look at** in JLCPCB's preview and at first power-up, with the expected voltage at each test point.
8. The full pin tables and rotation table, in a separate file in your temporary folder. Give its path.
