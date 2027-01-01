# Rev A: PCB layout

93.3 x 44.4 mm, 4 layers, all parts on the top. 306 footprints, 228 fitted. Nothing here has been simulated or built.

## Layers

| Layer | Use |
|---|---|
| F.Cu | Parts, power pours, short signals, ground fill |
| In1.Cu | Solid ground. No tracks |
| In2.Cu | Power areas: VBUS, +20V, +20V_AMP, +5V, +5V_LED, +3V3, and ground under the speaker terminals. No tracks |
| B.Cu | Ground fill, longer signals, speaker + outputs, U10 DRAIN copper |

## Stackup

Order JLCPCB **JLC04161H-7628** (4 layers, 1.6 mm, 1 oz outer, 0.5 oz inner; https://jlcpcb.com/impedance). The board file holds these numbers: 0.035 mm outer copper, 0.2104 mm prepreg (Er 4.4), 0.0152 mm inner copper, 1.065 mm core (Er 4.6).

A different stackup changes the USB impedance.

## USB and amp supplies

| Net | Routing |
|---|---|
| USB D+ and D-, U17 to R7 and R8 | 45.1 and 45.3 mm, top layer, no vias, 0.24 mm lines with a 0.16 mm gap, solid ground under the whole length. About 90 to 93 ohm differential **[calc]**, target 90 |
| +5V to R48 and R55 (both not fitted by default, so this path is only used if they are added) | In2 strip and B.Cu copper, 0.78 mm at the narrowest, 3 vias at each resistor |
| R48 and R55 to the amps' VBAT pins | Up to 0.5 mm, 0.25 mm in tight spots and at the pin |
| AMP_ISNS, R87 to GPIO27 | 47.6 mm on B.Cu, 0.15 mm. UART_RX was moved over slightly to make room |
| +20V_AMP at each amp | 0.75 mm at the narrowest between C44/C57 and C46/C59, with 5 vias near the pin. The PVDD pin itself is 0.2 mm wide |

The USB impedance comes from a 2D field calculation, not a JLCPCB result or a measurement. JLCPCB's impedance calculator can confirm it.

## Placement

- USB-C on the left: J10 (power, top) and J17 (audio, bottom), 12.85 mm apart, the spacing the USB-C specification recommends. Speaker terminals on the right, wires entering from the right edge.
- Power runs left to right along the top: J10, U10, U11, U14, then the two amps.
- The two amp channels use the same placement and pours, 17.7 mm apart. The signal tracks around them differ.
- Ground strap pads J19 (above AMP1) and J20 (below AMP2): 3.0 x 2.1 mm on the front, 4.5 x 2.1 mm on the back, joined by plated holes. They sit solid in the ground copper, without thermal gaps, for a low impedance at radio frequencies, so they need a strong iron. No solder paste, not in the BOM or CPL.
- LEDs: 3 rows of 12 along the bottom, data running right to left.
- The Raspberry Pi core (22 parts and their tracks) was turned 180 degrees as one block. Compared with the original board, no core track moved relative to U1.
- Mounting holes are 3.2 mm in from the sides. The lower pair sits above the LED rows by choice, so the LED spacing stays even.

## Datasheet layout rules used

| Part | Page | Applied |
|---|---|---|
| TAS2780 | 88 | PVDD, VBAT and bootstrap capacitors at the pins, output sense taken after the 0R links, ground pad vias |
| TPSM53603 | 23 | Capacitors at the VIN and VOUT corners, AGND joined at one point (NT1) |
| TPS25947 | 62-64 | ILM, ITIMER and dVdt parts next to U14, wide IN and OUT copper. **Not followed:** TI also wants vias under the chip (p.63). There are none, so look at U14 when measuring heat |
| TPS25730A | 45-49 | DRAIN pads on their own copper, top and bottom, joined by 6 vias and connected to nothing else |

## Checks

KiCad 10.0.6 DRC with the project's rules: 0 unconnected items, 0 differences from the schematic, **0 errors**. A second run with JLCPCB's published limits, read on 30 Dec 2026, also gives 0 errors. Both were repeated on 31 Dec 2026 after the changes below.

The first pass had 10 errors, all inside supplied footprints. The pads were trimmed on the board and in `CustomLibs/ioAmp60W.pretty`:

| Where | Before | Now | Rule |
|---|---|---|---|
| J10 and J17: locating-peg holes to the outer pads | 0.175 and 0.21 mm | 0.25 mm or more | 0.25 mm |
| U10 pads 20 and 23 (+20V to VBUS) | 0.10 mm | 0.20 mm | 0.15 mm |
| U10 pads 32 and 34 (VBUS to GND) | 0.10 mm | 0.15 mm | 0.15 mm |

Copper on In1, In2 and B.Cu is cut away under L1 and the VREG_LX node (rp2350.pdf figure 27). AMP_IRQ_N, GPIO28 (BUCK_TEMP) and GPIO29 (BTN_ADC) were rerouted around it.

62 warnings: 44 for the missing `RPI_COMPILED` library, 14 for USB-C outlines crossing the board edge, 3 for the pixel font on the back, 1 for a track end in the original Raspberry Pi core.

Passing DRC does not prove the board works.

## Changes of 31 Dec 2026

- **Ground around the core regulator.** From the first layout on, the ground pads of C6 and C7 were left out of the ground copper beside them, and that copper also reached under L1. Both now match Raspberry Pi's board (rp2350.pdf p.409 to p.414). Resistance from U1's VREG_PGND pin to C6 and C7 **[calc]**: 1.76 and 2.41 mohm, theirs 1.76 and 2.43, before 2.54 and 4.59.
- **USB-C shell legs.** J10 and J17 now get solder paste on all four shell legs, as on KiCad's own footprint for this part. The legs are 0.95 mm long in a 1.6 mm board, so they can't be soldered well from the back.
- **Ground area on In2.** Its right side is now 0.4 mm from the board edge like all other planes. It was 0.2 mm.
- **Guide lines** to test point numbers are 0.15 mm wide, JLCPCB's minimum. They were 0.12 mm.

Nothing else in the copper moved: all 2003 tracks and 814 vias are where they were.

## Check before ordering

- Check every rotation in JLCPCB's placement file, especially ICs, diodes, LEDs and electrolytic capacitors. Steps in the [README](../README.md#ordering-from-jlcpcb).
- Keep hands off the edge rails: C20, C22 to C24 and C85 to C88 are ceramic capacitors 1.0 to 2.4 mm from the long edges, and bending can crack them. A cracked C20 or C22 to C24 can short 20 V.
- **+20V_AMP and VBAT** are wider than in the first pass, but heating has not been calculated or measured. Check both amps at full power.
- TDM lines are 36 to 51 mm with 5 to 7 vias, slightly longer than in the first pass. Look at BCLK on a scope.
- Bottom-layer signals cross gaps between the In2 power areas. The ground fill beside them is the main return path.
- U12 has no label since 30 Dec 2026: TH1 took its place. U12 is the small chip below U11, to the right of U13.
- Every test point has its number on the front since 30 Dec 2026, so the map on the back is gone. Where there is no room beside a pad, a thin line joins it to its number: TP16, 25, 32, 34, 36 and 42 among others.
- Printed text has 0.15 mm lines and is 1.0 mm tall, JLCPCB's minimum, where there is room. 34 labels are still 0.8 to 0.9 mm and may print faintly.
- Ground runs unbroken around the whole edge on In1, and around the back except at the screw holes. On the front it is still cut at R44 and at R51/C56, whose pads sit too close to the top edge.
- Speaker polarity is printed on the front beside each terminal (TOP -, BOT +) and on the back at each pin.
