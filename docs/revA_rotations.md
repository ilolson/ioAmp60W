# Rev A: part rotations for JLCPCB

Checked 30 Dec 2026 on a copy of the board, by running the placement code of KiCad JLCPCB tools 2026.12.10 (Bouni) and comparing every pad with JLCPCB's own footprint for the exact LCSC number. Nothing on the PCB was rotated. D10, U12 and SW1 to SW4 got new LCSC numbers on 31 Dec 2026 and were compared again.

With the plugin's default rules, **42 fitted parts are placed wrong**. The rotation rules below fix all of them. Three more rules correct positions. **They were entered for this project on 30 Dec 2026**, the one for the new D10 on 31 Dec, and the order files were exported with them.

## Rules entered

To enter one again by hand: in the plugin, right-click the part, choose **Add Correction by LCSC**, and type the rotation. Leave both offsets at 0, except for the position rules below.

| LCSC number | Parts | Rotation | Without the rule |
|---|---|---|---|
| C52917434 | D14 to D49 (36 LEDs) | 0 | A built-in rule turns them 90 degrees, which is wrong for this version (V6) |
| C1517632 | C29 | 0 | A built-in rule turns it 180 degrees, which puts it in backwards |
| C42400188 | D10 | 270 | 90 degrees off |
| C523793 | none now (D10 until 31 Dec 2026) | 270 | Left over, does nothing |
| C7519 | U17 | 270 | 90 degrees off |
| C37208 | J14 (not fitted) | 270 | 90 degrees off |
| C492421 | none now (was J16) | 270 | Left over, does nothing |
| C42411119 | L1 | 180 | Backwards (note 1) |
| C480516 | J12, J13 | 180 | Speaker wires would enter from inside the board (note 2) |

### Position rules

JLCPCB places a part by its own footprint's origin. The plugin exports the centre of the pads. For these parts the two are not the same point, which showed up in JLCPCB's preview on 30 Dec 2026. That picture is not in this repository, and JLCPCB's help pages don't say it exactly. If they used the centre of the pads instead, only MK1 would be off enough to matter (0.39 mm), so look at MK1 first in the placement file.

| LCSC number | Parts | Rotation | Offset X | Offset Y | Without the rule |
|---|---|---|---|---|---|
| C5119248 | MK1 | 0 | 0 | -0.41 | 0.41 mm too low. Contacts reach the wrong pads and the sound hole is off |
| C3020560 | J10, J17 | 0 | 0 | -0.18 | 0.18 mm too far left |
| C5214951 | U15, U16 | 0 | 0 | -0.09 | 0.09 mm too far left |

Offsets are in mm and turn with the part, so Y on J10, J17, U15 and U16 (at -90 degrees) moves them right. With the rule, the sound hole in JLCPCB's MK1 footprint lands on ours at (117.20, 112.88).

**Enter each rule once.** The plugin adds it to the KiCad rotation when it exports. Do not also turn the part in JLCPCB's preview, and do not rotate the footprint on the PCB. The plugin uses one rule per part, and a part-number rule replaces the built-in one, so they never add up.

## Where the rules are saved

In `ioAmp60W/jlcpcb/project.db`, inside this project, together with the plugin's 59 built-in rules. The plugin uses this file for this board by itself.

**Do not turn on "Use global corrections" in the plugin for this project.** That deletes the project's rules. If it happens, enter all twelve rules again from this page. The plugin's CSV export of rules also leaves out part-number rules.

## Every polarized or multi-pin part

Final rotation = KiCad rotation + the one rule that applies. Sides are as seen from the top of the board, relative to the part's centre. "Default" is what the plugin exports before the new rules.

| Ref | Footprint | LCSC | KiCad rotation | Default rule matched | Default export | Rule added | Final rotation | Pin 1, our board | Pin 1, JLCPCB at final rotation | Result |
|---|---|---|---|---|---|---|---|---|---|---|
| **C29** | CP_Elec_6.3x7.7 | C1517632 | 90 | `^CP_Elec_6.3x7.7` (+180) | 270 | **0** | 90 | bottom (+) | bottom (+) | Match, 2 of 2 pads, + mark and cut corners agree |
| C40, C41 | CP_Radial_D10.0mm_P5.00mm | C178715 | 180 | NONE | 180 | - | 180 | right | right | Match, 2 of 2 pads, + mark agrees |
| C76 | CP_Elec_6.3x5.8 | C340733 | 0 | NONE | 0 | - | 0 | left | left | Match, 2 of 2 pads, + mark agrees |
| **D10** | TVS2200DRVR | C42400188 | 180 | NONE | 180 | **270** | 90 | bottom right | bottom right | Match, 7 of 7 pads |
| D12, D13 | D_SMA | C85098 | 0 | NONE | 0 | - | 0 | left | left | Match, 2 of 2 pads, cathode band agrees |
| **D14 to D49 (36)** | LED_WS2812B-2020_PLCC4_2.0x2.0mm | C52917434 | 0 | `^LED_WS2812B-2020_PLCC4_2.0x2.0mm` (+90) | 90 | **0** | 0 | top left | top left | Match, 4 of 4 pads |
| J4 | jst_sm03b-srss-tb-lf--sn- | C160403 | 180 | NONE | 180 | - | 180 | bottom right | bottom right | Match, 5 of 5 pads. JLCPCB numbers the two GND tabs the other way round |
| J10 | USB4105-GF-A | C3020560 | -90 (= 270) | NONE | -90 (= 270) | position only | -90 (= 270) | top right | top right | Match, 20 of 20 pads (USB pins share pads, e.g. A1 with B12) |
| **J12** | TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal | C480516 | 90 | NONE | 90 | **180** | 270 | wires enter from right | wires enter from right | Match on wire-entry side, not pad number (note 2) |
| **J13** | TerminalBlock_Phoenix_MKDS-1,5-2-5.08_1x02_P5.08mm_Horizontal | C480516 | 90 | NONE | 90 | **180** | 270 | wires enter from right | wires enter from right | Match on wire-entry side, not pad number (note 2) |
| **J14** | PinHeader_1x06_P2.54mm_Vertical | C37208 | 90 | NONE | 90 | **270** | 0 | left | left | Match, 6 of 6 pads. Not fitted |
| J15 | SM03B-SRSS-TB | C160403 | 180 | NONE | 180 | - | 180 | bottom right | bottom right | Match, 5 of 5 pads. GND tabs as at J4 |
| J17 | USB4105-GF-A | C3020560 | -90 (= 270) | NONE | -90 (= 270) | position only | -90 (= 270) | top right | top right | Match, 20 of 20 pads (USB pins share pads, e.g. A1 with B12) |
| **L1** | abracon_aota-b201610s3r3-101-t | C42411119 | 180 | NONE | 180 | **180** | 0 | dot top right (+1V1 side) | dot top right | Match on polarity dot, not pad number (note 1) |
| MK1 | IM72D128V01XTMA1 | C5119248 | 0 | NONE | 0 | position only | 0 | top right | top right | Match, 5 of 5 pads |
| SW1 | wurthelek_434133025816 | C2681476 | 90 | NONE | 90 | - | 90 | bottom left | bottom left | Match, 4 of 4 pads. Either way round works |
| SW2 | wurthelek_434133025816 | C2681476 | 90 | NONE | 90 | - | 90 | bottom left | bottom left | Match, 4 of 4 pads. Either way round works |
| SW3 | wurthelek_434133025816 | C2681476 | 90 | NONE | 90 | - | 90 | bottom left | bottom left | Match, 4 of 4 pads. Either way round works |
| SW4 | wurthelek_434133025816 | C2681476 | 90 | NONE | 90 | - | 90 | bottom left | bottom left | Match, 4 of 4 pads. Either way round works |
| U1 | rpi_rp2350a_vias | C41378174 | 180 | NONE | 180 | - | 180 | bottom right | bottom right | Match, 61 of 61 pads |
| U10 | TPS25730ADREFR | C55128590 | 90 | NONE | 90 | - | 90 | bottom | bottom | Match, 44 of 44 pads (its merged pads cover pins 20-22, 23-25, 32-33, 34-35) |
| U11 | TPSM53603RDAR | C2860943 | 90 | NONE | 90 | - | 90 | bottom left | bottom left | Match, 15 of 15 pads |
| U12 | TLV75733PDRVR | C2861750 | 0 | NONE | 0 | - | 0 | top left | top left | Match, 7 of 7 pads |
| U13 | LP5912-1.8DRVR | C2876234 | 0 | NONE | 0 | - | 0 | top left | top left | Match, 7 of 7 pads |
| U14 | TPS259470ARPWR | C3662799 | 90 | NONE | 90 | - | 90 | bottom left | bottom left | Match, 10 of 10 pads |
| U15 | TAS2780RYAR | C5214951 | -90 (= 270) | NONE | -90 (= 270) | position only | -90 (= 270) | top right | top right | Match, 30 of 30 pads |
| U16 | TAS2780RYAR | C5214951 | -90 (= 270) | NONE | -90 (= 270) | position only | -90 (= 270) | top right | top right | Match, 30 of 30 pads |
| **U17** | USBLC6-2SC6 | C7519 | 0 | NONE | 0 | **270** | 270 | top left | top left | Match, 6 of 6 pads |
| U18 | SN74AHCT125RGYR | C2675532 | 0 | NONE | 0 | - | 0 | bottom left | bottom left | Match, 15 of 15 pads |
| X1 | generic_xtalcc320x250x80-4 | C20625731 | 180 | NONE | 180 | - | 180 | top right | top right | Match, 4 of 4 pads. Either way round works |

1. **L1:** pad numbers mislead here. JLCPCB's drawing has the polarity dot at its pad 2; ours is at pad 1. The dot must be on the +1V1 side (rp2350.pdf figures 26 and 28), and the datasheet says the direction matters.
2. **J12, J13:** both pads are the same, so pad numbers cannot show a reversed part. The wires enter on the face 4.6 mm from the pins. That face is at the board edge on our board, and on the opposite side in JLCPCB's model.

C29 was a Panasonic EEHZK1V560P (C542445) until 30 Dec 2026. JLCPCB has no footprint for that one, so its rotation could not be checked. It is now a KEMET A768EB566M1VLAS042.

D10, U12 and SW1 to SW4 are in-stock parts with the same pins and pads since 31 Dec 2026, so the footprints keep their old names. On the pictures of JLCPCB's footprints their pads are at most 0.06 mm (D10), 0.04 mm (U12) and 0.18 mm (buttons) from ours.

J14 is not fitted since 30 Dec 2026. Its holes stay on the board, but it is left out of the BOM and CPL. Its rule stays saved in case it is fitted later (rotation 0 in the CPL). J16 was removed from the board on 30 Dec 2026, and SW3 and SW4 took its place. J18 is bare pads on the back, so it is not in the BOM or CPL either.

The other 162 fitted parts are resistors, ceramic capacitors, 0R links and the thermistor TH1. They have no direction, no rule matches them, and they export at their KiCad rotation.

## Checked in JLCPCB's preview

Checked on 30 Dec 2026 against a picture of the preview. Every polarized and multi-pin part is turned the right way, including C29, L1, all 36 LEDs, and J12 and J13 (wires enter from the board edge). The picture was taken before the position rules were added, so check MK1, J10, J17, U15 and U16 once more after uploading the new CPL. SW3, SW4 and TH1 were added later too.

**JLCPCB does not build from the preview.** Its engineers make a placement file from the BOM, the CPL and the printed marks, and a printed mark wins over the CPL angle ([JLCPCB help](https://jlcpcb.com/help/article/how-to-check-and-confirm-parts-placement-before-assembly)). The printed marks were compared with pin 1 of every part in the table on 31 Dec 2026, and all agree. J4 and J15 have no mark, but their pads fit only one way round. Choose "Confirm Parts Placement" when ordering, then go through the table above with that file open.

Not verified: that the parts sit in JLCPCB's reels the way its footprints say.

## When exporting

The files to upload are in `ioAmp60W/jlcpcb/production_files/`. If the board changes, export again from the plugin.

The files of 31 Dec 2026 were made without the plugin, by a script with the same settings and rules. Run on the 30 Dec board, it gave the same files as the plugin, apart from dates.

Use the plugin's CPL file, not KiCad's own placement export. KiCad's puts U11 2.75 mm off centre, and J4, J10, J15 and J17 more than 2 mm off.

Positions (Mid X, Mid Y) of the parts with position rules: MK1 **17.20, -31.79**, J10 **5.00, -11.28**, J17 **5.00, -24.13**, U15 **71.78, -8.45**, U16 **71.78, -26.15**.

These lines in the CPL should read (checked in the 31 Dec 2026 export): C29 **90**, D14 to D49 **0**, D10 **90**, U17 **270**, L1 **0**, J12 and J13 **270**.
