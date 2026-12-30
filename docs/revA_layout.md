# Rev A: PCB layout, first pass

93.3 x 44.4 mm, 4 layers, all parts on the top. 292 footprints, 218 fitted. Nothing here has been simulated or built.

## Layers

| Layer | Use |
|---|---|
| F.Cu | Parts, power pours, short signals, ground fill |
| In1.Cu | Solid ground. No tracks |
| In2.Cu | Power areas: VBUS, +20V, +20V_AMP, +5V, +5V_LED, +3V3, and ground under the speaker terminals. No tracks |
| B.Cu | Ground fill, longer signals, speaker + outputs, U10 DRAIN copper |

## Placement

- USB-C on the left: J10 (power, top) and J17 (audio, bottom), 12.6 mm apart. Speaker terminals on the right, wires entering from the right edge.
- Power runs left to right along the top: J10, U10, U11, U14, then the two amps.
- The two amp channels use the same placement and pours, 17.7 mm apart. The signal tracks around them differ.
- LEDs: 3 rows of 12 along the bottom, data running right to left.
- The Raspberry Pi core (22 parts and their tracks) was turned 180 degrees as one block. Compared with the original board, no core track moved relative to U1. C16 moved 0.01 mm.
- Mounting holes are 3.2 mm in from the sides. The lower pair sits above the LED rows, not in the board corners.

## Datasheet layout rules used

| Part | Page | Applied |
|---|---|---|
| TAS2780 | 88 | PVDD, VBAT and bootstrap capacitors at the pins, output sense taken after the ferrites, ground pad vias |
| TPSM53603 | 23 | Capacitors at the VIN and VOUT corners, AGND joined at one point (NT1) |
| TPS25947 | 62-64 | ILM, ITIMER and dVdt parts next to U14, wide IN and OUT copper |
| TPS25730A | 45-49 | DRAIN pads on their own copper, top and bottom, joined by 6 vias and connected to nothing else |

## Checks

KiCad 10.0.6 DRC with the project's rules: 0 unconnected items, 0 differences from the schematic, **10 errors**. All 10 are spacings inside supplied footprints, not tracks:

| Errors | Where | Actual | Rule |
|---|---|---|---|
| 8 | J10 and J17: locating-peg holes to the outer pads | 0.175 and 0.21 mm | 0.25 mm |
| 1 | U10 pads 20 and 23 (+20V to VBUS) | 0.10 mm | 0.15 mm |
| 1 | U10 pads 32 and 34 (VBUS to GND) | 0.10 mm | 0.15 mm |

50 warnings: 34 for the missing `RPI_COMPILED` library, 14 for USB-C outlines crossing the board edge, 2 for track ends in the original Raspberry Pi core.

Passing DRC does not prove the board works.

## Check before ordering

- Ask the board maker about the 10 spacings above. The USB4105 `PegClearance` footprint would remove the 8 at J10 and J17.
- **USB D+ and D-** are not a controlled-impedance pair. D+ is 43.5 mm with no vias, D- is 38.6 mm with 2 vias. This is meant for 12 Mbit/s only.
- **+5V to the amps' VBAT resistors (R48, R55)** is one 0.25 mm track. Check it against the VBAT current of the chosen power mode.
- **+20V_AMP** reaches each amp through a top strip about 0.4 mm wide at its narrowest plus 2 vias at C46/C59. Check heating at full power.
- TDM lines are 34 to 44 mm with 2 to 6 vias. Look at BCLK on a scope.
- Bottom-layer signals cross gaps between the In2 power areas. The ground fill beside them is the main return path.
- 14 test points have no number printed on the board: TP10, 16, 25, 28, 29, 30, 33, 35, 38, 40, 42, 43, 46, 47. Their names are on the F.Fab layer.
- Speaker polarity is printed on the back only.
