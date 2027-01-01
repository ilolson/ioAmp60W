# Rev A: full verification checklist

Work through it in order. Parts 1 and 2 come before ordering, part 3 when the boards arrive, parts 4 to 8 on the bench.

**The expected values are claims to disprove, not evidence.** They come from calculations, datasheets and the design files. No board has been built. Measure first, then compare.

## How to use it

- Write the measured number, not just a tick. Mark each line PASS, FAIL or N/A.
- **[calc]** is a calculated value, **[limit]** a stop value chosen here, not a datasheet limit.
- **STOP** lines must pass before you go on.
- Never skip a failed line. Write it in the log at the end.
- Do parts 3 to 6 on every board. Parts 7 and 8 need one board only, and may damage it.

| | |
|---|---|
| Commit checked | The one of 1 Jan 2027 that moves C20 (parts 1 and 2, files only). 06af318 was checked in full. Since then C20 moved and the order files are new: 1.1, 1.3, 1.10, 2.2, the comparison with the schematic and the placement of all 228 parts were checked again. The other changes are notes, the board's title and a net class |
| Order number and date | |
| Board number | |
| Checked by | Parts 1 and 2, files only: Claude, 31 Dec 2026, and again with other tools on 1 Jan 2027 |

**You need:** multimeter, oscilloscope, USB-C power meter, Raspberry Pi Debug Probe, a plain 5 V USB-A port with an A-to-C cable, 20 V chargers (45, 60 and 100 W), a 3 A and a 5 A USB-C cable, two cheap 4 ohm speakers, two 4 ohm power resistors (50 W or more, on a heatsink), a thermometer or thermal camera, a soldering iron, a fine saw or rotary tool for the edge rails (with mask and glasses).

---

## 1. Design files

Work on a copy: opening the project in KiCad can change its files. Compare with datasheets, not with the notes in `docs/`.

| # | Check | Expected | Result |
|---|---|---|---|
| 1.1 | DRC after refilling zones, with schematic comparison | 0 errors, 0 unconnected, 0 differences, 62 warnings | PASS. 0, 0, 0, 62. Refilling the zones changes no copper |
| 1.2 | ERC | 2 errors (U1 pin 46 and +1V1 "not driven", from Raspberry Pi's design), 113 warnings | PASS. 2 errors (the two expected), 113 warnings |
| 1.3 | DRC again with JLCPCB's limits, **read from their website that day** | 0 errors. The last run used limits from memory | PASS. 0 errors. First run was 0.004 mm short at one via, fixed, see log |
| 1.4 | Every chip's pins against its datasheet, power and ground first | No mismatch. TAS2780 (p.3) and ESTVS2200 (p.2) are drawn from below | PASS. U1, U10 to U18, MK1, D10, J10 and J17. Both bottom views checked against the pads |
| 1.5 | Every pin on +20V, +20V_EFUSE, +20V_AMP and VBUS_PWR | Rated for the highest voltage it can see | PASS. Lowest limits: 28 V (U10, U14), 26 V (U15, U16, behind the 22.8 V cut-off of U14). The amps also allow at most 22 V between PVDD and VBAT1S (tas2780.pdf p.4), which 20 V +5 % keeps |
| 1.6 | R20 to R25 on U10 | 20 V, 5 A request (R22 10k, R23 10k, R24 43k, R25 10k) | PASS. Codes 0, 7, 5, 3: 20 V, 5 A, 5 A |
| 1.7 | R42 on U14 | 680 ohm: 4.3 to 5.4 A **[calc]** | PASS. 4.90 A typical, about 4.3 to 5.4 A. Below the 750 ohm of TI's UL listing, see log |
| 1.8 | R32 and R33 on U11 | 5.02 V **[calc]** | PASS. 5.016 V typical |
| 1.9 | Polarity of C29, C40, C41, C76, D10, D12, D13 and all LEDs | Matches the real part's marking | PASS in the design files. The placed parts are checked in 2.8 and 3.2 |
| 1.10 | Not fitted: C55, C56, C68, C69, D11, J11, J14, R21, R48, R55, R74. J18, J19 and J20 are bare pads | Missing from BOM and CPL | PASS. None of them in either file |
| 1.11 | SW1 to SW4 pin pairs against SHOU HAN's drawing of the TS3425BA | Pads 1 and 2 joined, 3 and 4 joined. | PASS. SHOU HAN joins 1 with 2 and 3 with 4, same numbering and pads as ours |
| 1.12 | J12, J13, C40, C41, L1 and X1 against the makers' drawings | Pads, holes and height fit. | PASS, with notes on C40, C41 and L1 in the log |
| 1.13 | Firmware: `./tests/run.sh`, then a clean build for your speakers | 0 failed, 0 warnings | PASS. 276 checks, 0 failed. 4 and 8 ohm builds: 0 warnings |
| 1.14 | VBUS_DET (U1 pin 31) against the chip's own pull-down, AUDIO at 4.4 to 5.5 V | 2.0 V or more, and below 3.63 V with the board off | PASS. 2.26 V at least, 3.30 V at most. Failed with the first R75 and R76, see log |
| 1.15 | Copper around the core regulator (U1 pins 46 to 50, C6, C7, L1) against Raspberry Pi's board | Same | PASS. Failed until 31 Dec 2026, see log |

## 2. Order page

| # | Check | Expected | Result |
|---|---|---|---|
| 2.1 | Uploaded files come from `production_files/` of the commit above | Same files. Nothing newer in KiCad | |
| 2.2 | Fresh Gerber export against the zip | Same, apart from dates | PASS. Exported on 1 Jan 2027 after C20 moved, by a script that gives the earlier files line for line. Every pin was also traced through the finished Gerber and drill files: 881 pins, 194 nets, no break, no short. Against the earlier zip only C20 and the copper around it differ |
| 2.3 | Board and assembly options, remarks | As in the [README](../README.md#ordering-from-jlcpcb). Size 93.3 x 44.4 mm, about 93.3 x 70.4 mm with JLCPCB's rails. Above all: rails stay on, "Depanel boards & edge rail before delivery" on No | Size in the files is 93.3 x 44.4 mm. Options still to choose on the page |
| 2.4 | BOM after upload | 64 lines, 228 parts, nothing swapped or unselected | Files: 64 lines, 228 parts, BOM and CPL agree. Upload still to do |
| 2.5 | Stock | Enough for all boards. Tightest: TAS2780 (2 per board), C29, J10 and J17 | Free to book on 31 Dec 2026: TAS2780 44, so 22 boards at most. C29 88, J10 and J17 164, L1 401, U18 476, U11 661, U10 963. Every line in stock |
| 2.6 | RP2354A stepping, ask JLCPCB | A3 or later | Expected A4: the RP2354 was launched together with A4, and [A3 was never sold to customers](https://www.raspberrypi.com/news/rp2350-a4-rp2354-and-a-new-hacking-challenge/). LCSC's photo shows an A4 too. Still ask, and look for the A4 suffix on the chip in 3.1 |
| 2.7 | **STOP.** Placement file (Order History, Confirm Parts Placement), pin 1 of every chip: U1, U10 to U18, D10 | As in the "Pin 1" columns of [revA_rotations.md](revA_rotations.md) | |
| 2.8 | **STOP.** Placement file, polarity: C29, C40, C41, C76, D12, D13, D14 to D49, L1 | As in the same table | |
| 2.9 | Placement file, J12 and J13 | Wires enter from the right edge | |
| 2.10 | Placement file, MK1 first, then J10 and J17 | Centred on their pads, mic hole open. If JLCPCB used another reference point than we expect, MK1 would sit 0.39 mm off | |
| 2.11 | JLCPCB's file review questions | Read each one. Don't approve a rotation change without checking it | |

## 3. Boards arrived, no power

| # | Check | Expected | Result |
|---|---|---|---|
| 3.0 | Edge rails | Still attached. Leave them on until 6.16. If they are gone: look for cracks in C22 to C24, and replace them if TP1 reads low in 3.6 | |
| 3.1 | Look at both sides under magnification | No bridges, missing parts, tilted parts or solder balls. Look hardest at U1, U10, U14, U15, U16 | |
| 3.1a | The 8 shell legs of J10 and J17 | Solder in every hole. The legs end inside the board, so add solder from the top if one is empty | |
| 3.2 | Pin 1 and polarity marks on the real board, as in 2.7 and 2.8 | All correct | |
| 3.3 | Mic hole at the back below MK1 | Open and clean | |
| 3.4 | Printed labels | Readable. "50", "22" and "58" sit beside their own pads | |
| 3.5 | Two USB-C plugs side by side, speaker wires in J12 and J13, screws in all four holes | All fit, no screw head touches a part | |
| 3.6 | **STOP.** Resistance to ground at TP1, 2, 3, 4, 5, 6, 7, 21, 48 and 59 | None below 10 ohm **[limit]**. Let the reading settle, the capacitors charge first | |
| 3.7 | TP7 to ground, settled | 2.2k or a little less (R44) | |
| 3.8 | Resistance TP1 to TP2, TP2 to TP7, TP3 to TP5, TP5 to TP21 | No short. TP3 to TP4 and TP4 to TP59 do read 0 ohm, through R35 and R36 | |
| 3.9 | J18: 5V pad to TP3, GND pad to TP17 | 0 ohm each, and matching the printed labels | |
| 3.9a | J19 and J20 (GND strap pads), both sides, to TP17 | 0 ohm each | |
| 3.10 | J12 and J13: "+" and "-" to ground, and to each other | No short | |

## 4. First power

No speakers and no strip. USB meter in the POWER cable. **Before each soldering step, unplug and wait 10 s, then check that TP7 is below 1 V.** Keep the probe tip clear of TP7 when measuring TP50: 20 V on TP50 can destroy the RP2354A.

### 4a. 5 V port, links R35, R36 and R43 removed

| # | Check | Expected | Result |
|---|---|---|---|
| 4.1 | **STOP.** Current | Below 0.1 A **[limit]** | |
| 4.2 | TP1, TP2 | About 5 V | |
| 4.3 | TP3 | About 4.9 V, following the port | |
| 4.4 | TP4, TP7 | 0 V | |
| 4.5 | TP8 | About 3.3 V | |

### 4b. R35 fitted, chip still blank

| # | Check | Expected | Result |
|---|---|---|---|
| 4.6 | **STOP.** TP5 | 3.2 to 3.4 V **[limit]** | |
| 4.7 | TP21, TP22 | 1.75 to 1.85 V **[limit]**, about 3.3 V | |
| 4.8 | TP48 | About 1.1 V | |
| 4.9 | **STOP.** TP12, TP25, TP28 | 0 V: amps and their supply stay off without firmware | |

### 4c. R36 fitted, firmware loaded

| # | Check | Expected | Result |
|---|---|---|---|
| 4.10 | Also connect AUDIO to the computer. Hold BOOT, press RESET, let go of BOOT, then `./flash.sh` | Loads and verifies | |
| 4.10a | TP46 with AUDIO plugged in, then pulled out | 2.2 to 3.3 V, then below 0.8 V. If too low, the computer never sees the board: check R75 and R76 | |
| 4.11 | Type `strip 0`, then `status` | State "waiting for 20 V", charger "no USB PD contract" | |
| 4.12 | LEDs | Middle row pulses amber, all 12 the same | |
| 4.13 | Current with the LEDs on | Below 0.5 A | |
| 4.14 | TP41 | About 1/16 of TP2, and `status` agrees with TP2 | |

### 4d. 20 V charger of 45 W or less, R43 still removed

| # | Check | Expected | Result |
|---|---|---|---|
| 4.15 | **STOP.** Scope on TP4 while plugging in, 10 times | Never above 5.3 V (the LEDs' limit), no dips or restarts. Usual chargers should give 5.1 to 5.2 V, at worst 5.65 V for some 10 us **[calc]**. If it goes above 5.3 V, see below | |
| 4.16 | TP2, TP41 | 19 to 21 V, about 1.25 V | |
| 4.17 | TP3 and TP4 | 4.85 to 5.2 V **[calc]** | |
| 4.18 | `status`, charger line | Matches the charger's label | |
| 4.19 | TP6 | Ramps to 20 V in about 0.1 s, then switches off as the firmware sees amp faults | |
| 4.20 | After 5 faults | State "locked after faults", LEDs pulse red. This is correct here | |

**If 4.15 shows more than 5.3 V:** unplug and take R36 out, so the LEDs are safe. The chips on this rail allow 6 V or more. Solder a 470 uF low-ESR polymer capacitor, 6.3 V or more, between 5V (+) and GND (-) of J18. It should make the overshoot about 40 % smaller **[calc]**. Repeat 4.15, and fit R36 again once it passes. Without R36 everything but the LEDs and the strip works. The strip must then have no capacitor of its own: U11 allows 1000 uF in all.

### 4e. R43 fitted

| # | Check | Expected | Result |
|---|---|---|---|
| 4.21 | **STOP.** `status` | "running", no faults, both amps about 20 V | |
| 4.22 | Current | Below 0.3 A **[limit]** | |
| 4.23 | TP7 on a scope at start | Smooth ramp, about 0.1 s | |
| 4.24 | TP24, TP27 | About 1.8 V | |
| 4.25 | Touch-free temperature check after 10 minutes | No part unexpectedly hot. Write down U11, U14, U15, U16 | |

## 5. Signals

| # | Check | Expected | Result |
|---|---|---|---|
| 5.1 | TP33 (BCLK) | 6.143 MHz, clean edges | |
| 5.2 | TP34 (FSYNC) | 47.99 kHz | |
| 5.3 | TP42 (MIC_CLK) | 3.071 MHz, 48 to 52 % duty | |
| 5.4 | TP39, 54, 55 (LED data) | High 0.33 us for a 0 and 0.65 us for a 1, whole bit 1.30 us | |
| 5.5 | TP21 ripple while playing | Steady, no ringing (10.4 uF against the regulator's 10 uF limit) | |
| 5.6 | TP5 and TP4 ripple with LEDs and music | Write it down. No chip resets | |

## 6. Functions

| # | Check | Expected | Result |
|---|---|---|---|
| 6.1 | One speaker on AMP1, `vol -40`, `tone 440`, then louder | Clean tone, no fault | |
| 6.2 | `status` during the tone | Ohms close to the speaker's | |
| 6.3 | Same on AMP2 | Same | |
| 6.4 | Left and right from a computer | Left is AMP1, right is AMP2 | |
| 6.5 | Both speakers, mono bass, swap one speaker's wires as a test | Bass is stronger the way the labels say | |
| 6.6 | Sound card on macOS, Windows and Linux, 16 and 24 bit | Works without a driver, no dropouts in 1 hour | |
| 6.7 | "late blocks" in `status` over that hour | Hardly rises while playing | |
| 6.8 | Microphone recording | Clear voice, no buzz from amps or LEDs | |
| 6.9 | LED rows during music | Top row left, bottom row right, no flicker or wrong colours | |
| 6.10 | VOL - and VOL + with a computer | Move the computer's volume, repeat when held | |
| 6.11 | Both VOL buttons together | Mute | |
| 6.12 | Unplug AUDIO, then press VOL + | Board volume changes by 2 dB (fixed in firmware, never tested) | |
| 6.13 | BOOT pressed while playing | Nothing happens | |
| 6.14 | `off`, `on`, `reset`, `bootsel` | Do what the README says. LEDs go dark in `bootsel` | |
| 6.15 | Debug Probe on J4 and J15 | Both connect | |
| 6.16 | Now cut off the edge rails: board flat, fine saw, rotary tool or knife, on the rail's side of the groove. **Never bend or snap them.** Then measure TP1 to ground again | Same as in 3.6. If it is lower, one of C22 to C24 has cracked | |

## 7. Power, heat and chargers

Use the power resistors instead of speakers for 7.5 to 7.10. **Stop at once if a part smells, or passes 110 C outside [limit].**

| # | Check | Expected | Result |
|---|---|---|---|
| 7.1 | 45 W charger, loud music | `status` shows 2.25 A. Charger never drops out | |
| 7.2 | 60 W charger, loud music | Shows 3 A. Never drops out | |
| 7.3 | 100 W charger with a 5 A cable | Shows 5 A | |
| 7.4 | 100 W charger with a 3 A cable | Shows 3 A | |
| 7.5 | **STOP.** Highest current in the POWER cable, 100 W charger, everything on | About 4.5 A on average. Never above 5 A for more than a moment: J10 is rated 5 A and the eFuse alone would allow more | |
| 7.6 | "Amps draw" in `status` against the USB meter, idle current taken off | Within about 15 % | |
| 7.7 | Efficiency: speaker watts divided by extra input watts, at 2, 8 and 16 W per channel | 85 % is assumed. TI gives no figure for this amp mode. If lower, change `AMP_EFFICIENCY` | |
| 7.8 | Steady tone from a computer on both channels for 1 hour, as loud as the firmware allows, at your warmest room temperature | No shutdown. Write down the power and both amp temperatures. The firmware lowers the power from 95 C: expect about 10 W per channel into 4 ohm at 25 C, 8 W at 40 C **[calc]** | |
| 7.9 | U14 and J10 at the end of 7.8 | Write down. Plug not too hot to hold | |
| 7.10 | R43 and the copper near U14 pin 5 | No hot spot | |
| 7.11 | 5 V port, and a charger without 20 V | Everything but the amps works | |
| 7.12 | Weak 5 V port with a long cable | Starts or stays off. If it keeps restarting, write it down | |
| 7.13 | Pull POWER while playing, 10 times | At most a pop. Starts again each time, never "locked after faults" | |
| 7.14 | Touch both leads of a speaker wire together at low volume | Fault, retry after 2 s, no damage. **Can kill the amp** | |

## 8. LED strip

Solder the strip only after part 7 passes. Check 5V, DATA and GND against the strip's own print twice: reversed power likely kills the strip, and there is no fuse. Use 0.5 mm2 wire or thicker, and at most 470 uF on the strip.

| # | Check | Expected | Result |
|---|---|---|---|
| 8.1 | 8 to 10 LEDs, `strip` set to that number, `led 20` | Right colours, all LEDs work | |
| 8.2 | Meter in the strip's 5 V wire, full strip, up to `led 100`, loud music | **STOP** above 1.5 A. Close to or below the `status` figure | |
| 8.3 | Voltage at the far end of the strip | Above 4.5 V **[limit]** | |
| 8.4 | Strip over 60 LEDs: `strip` set to its length, press RESET while it is lit | LEDs past number 60 go dark at once (fixed in firmware, never tested) | |
| 8.5 | 30 minutes at the highest level, thermometer on U11 | Write down U11 and the `status` temperature. U11 below 110 C **[limit]** | |
| 8.6 | Basic USB port | Strip dark, board LEDs work | |

## 9. Finished product

| # | Check | Expected | Result |
|---|---|---|---|
| 9.1 | Everything in the enclosure, 7.8 repeated | Still no shutdown | |
| 9.2 | Enclosure | Hole for the mic at the back, room for the capacitors (16 mm, up to 17.5 mm), air for the amps | |
| 9.3 | FM radio beside the board and speaker wires | Write down any interference: there is no output filter | |
| 9.4 | 8 hours of music | No fault, no restart in the console | |
| 9.5 | Only if you sell it | Own USB ID instead of CAFE:4A60, and radio emission and safety tests by a lab | |

---

## Log

| # | Measured | What was wrong | Fix | Checked again |
|---|---|---|---|---|
| 1.3 | 0.296 mm on the inner layers, from the J17 shell slot SH2 (GND) to the VBUS_AUDIO via at (108.15, 108.025) | JLCPCB lists 0.30 mm from a pad hole to inner copper | Via moved 0.1 mm to (108.25, 108.025), order files exported again | DRC with JLCPCB's limits: 0 errors |
| 1.3 | Printed text 0.8 to 0.9 mm tall, 106 texts | JLCPCB lists 1.0 mm. They may print faintly | 74 enlarged to 1.0 mm. 32 have no room and stay small | Every label still beside its own pad in the render |
| 1.3 | Label "50" was partly under J4 and read as "5" | TP50 is the pad that 20 V would destroy the RP2354A through | Moved to the left of TP50, turned 90 degrees | Readable in the render |
| 1.7 | R42 680 ohm | TI's UL 2367 listing of U14 needs 750 ohm or more. Works without it, matters only if you sell it | Kept: 750 ohm would lower the limit to about 4.4 A and cost loudness. Change it if you sell it | |
| 1.12 | C40 and C41: 10 mm +/-0.5, 16 mm +/-1.5, placed 10.5 mm apart | Two cans at the largest size would touch. Height up to 17.5 mm | Kept: C41 can move only 0.05 mm before LED tracks need rerouting, and the cans have insulating sleeves. Look at the gap in 3.1 | |
| 1.12 | L1 pads 0.7 x 1.7 mm, 0.7 mm apart | Abracon suggests 1.0 x 1.6 mm, 1.0 mm apart. Ours are Raspberry Pi's own pads and cover the contacts | None. Look at L1 in 3.1 | |
| 1.14 | VBUS_DET 1.1 to 2.0 V with a computer on AUDIO, 2.0 V needed **[calc]** | R75 100k and R76 150k are too weak against the chip's own pull-down, which is on after a reset. The computer might never have found the board | R75 10k, R76 15k. The firmware also turns the pull-down off | 2.26 V or more. On the bench in 4.10a |
| 1.15 | Resistance from U1's VREG_PGND pin to C7 4.59 mohm, 2.43 on Raspberry Pi's board **[calc]** | The ground pads of C6 and C7 were left out of the copper beside them, and ground copper reached under L1. The chip's 1.1 V could have been noisy | Both as on Raspberry Pi's board | 2.41 mohm |
| 1.4 | C10 at U1 pin 23 was 100 nF | rp2350.pdf p.401 and p.413 ask for 4.7 uF there | 4.7 uF, same part as C9 | |
| 1.4 | FLT pin of U14 also goes low for a moment when current flows back from C40 and C41 (tps25947.pdf p.38) | The firmware would have counted each one as a fault, and 5 in a minute keep the amps off | Firmware: counts only if it stays low for 50 ms. A real fault lasts about 110 ms | Simulated. On the bench in 7.13 |
| 1.12 | Shell legs of J10 and J17 had no solder paste | GCT's drawing marks them as solder areas. They hold the connector, and are too short to solder well from the back | Paste added, as on KiCad's own footprint | In the paste file. On the board in 3.1a |
| 1.3 | Ground area on In2 0.2 mm from the right edge, guide lines 0.12 mm wide | Allowed with nothing to spare (0.2 mm), and below JLCPCB's 0.15 mm for printed lines | 0.4 mm and 0.15 mm | DRC with JLCPCB's limits: 0 errors |
| 2.3 | C20 1.35 mm and C22 to C24 2.38 mm from the top edge, all across it | The README asked JLCPCB to take the rails off by machine. They only do it by hand, along a V-cut, which bends the board. A cracked C20 can short the 20 V input | C20 moved: now 5.4 mm from the edge and along it. C22 to C24 stayed, so the order remark asks for the rails to stay on, and you cut them off | DRC, net tracing and placement of the new files: no error. Rails in 3.0 and 6.16 |
| 4.15 | +5V 5.3 to 5.65 V for some 10 us at worst **[calc]** | The LEDs allow 5.3 V, and this list did not say what to do | Fix described below 4.20 | On the bench in 4.15 |
| 7.8 | About 10 W per channel nonstop into 4 ohm, 14 W into 8 ohm, at 25 C **[calc]** | The README said 16 to 18 W | README corrected. The firmware already protects the amps | On the bench in 7.8 |
| 1.4 | FB1 to FB4, R35, R36, R43 | Notes on two sheets named an older part, 50 A | Notes name the ordered part, 70 A | Netlist unchanged |
| 2.5 | U12, D10 and SW1 to SW4 could only be pre-ordered | The order would have waited for them | In-stock parts with the same pins and pads: TLV75533P, ESTVS2200, TS3425BA | Pins against the makers' datasheets, pads against JLCPCB's footprints |

## Sign-off

- [ ] **Ready to order:** parts 1 and 2 pass
- [ ] **Safe to connect speakers:** parts 3 to 5 pass
- [ ] **Safe for loud use:** parts 6 and 7 pass
- [ ] **Safe with an LED strip:** part 8 passes
- [ ] **Rev A accepted:** everything passes, or every open point is in the log with a decision
