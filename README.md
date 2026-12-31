# ioAmp60W

A USB-C powered stereo speaker amplifier board built around the Raspberry Pi RP2354A. One USB-C port takes 20 V power and a second one connects to a computer for audio. It also has a microphone, 36 RGB LEDs, volume buttons, and pads for an LED strip.

![Top view of the board](docs/images/ioAmp60W_top.png)

*KiCad render. The LEDs are drawn with a similar part's 3D model.*

> **Status: rev A, not built or tested yet.** The design has been checked on paper only. The [firmware](firmware/) builds, but has never run on a board.

The board asks its USB-C charger for up to 100 W (20 V, 5 A) and also works with smaller 20 V chargers, which only lowers the peak loudness. Nonstop audio is limited by heat to an estimated 16 to 18 W per channel. A bigger charger helps short bursts. None of this has been measured.

## What's on it

| Part | Job |
|---|---|
| RP2354A (U1) | Microcontroller with built-in flash |
| 2 x TAS2780 (U15, U16) | Class-D speaker amps, one per channel |
| TPS25730A (U10) | Asks the USB-C charger for 20 V, up to 5 A |
| TPS25947 (U14) | Switches the amp power on and off, limits it to about 4.9 A, and lets the RP2354A measure it |
| TPSM53603 (U11) | Makes 5 V from 20 V |
| TLV75733P (U12), LP5912 (U13) | Make 3.3 V and 1.8 V |
| IM72D128 (MK1) | Digital microphone |
| 36 x WS2812B-2020 | RGB LEDs, 3 rows of 12, driven through U18 |
| TH1 | Thermistor beside U11, so the firmware can dim an LED strip when the 5 V converter gets hot |

The board is 93.3 x 44.4 mm with 4 layers. All parts are on the top. The LED strip pads are on the back.

## Connectors

| Label | Use | Pins |
|---|---|---|
| POWER, 20V IN (J10) | Power. USB-C PD charger with 20 V, 3 A or more. For full power: 100 W charger and a 5 A cable. On a plain 5 V port everything but the amps runs | |
| AUDIO (J17) | USB to the computer. Does not power the board | |
| AMP1, AMP2 (J12, J13) | Speakers, 4 or 8 ohm (never below 3.2 ohm) | Top -, bottom + |
| SWD (J4) | Raspberry Pi Debug Probe, port D | SWCLK, GND, SWD |
| UART (J15) | Raspberry Pi Debug Probe, port U | RX (into the board), GND, TX |
| I2S MIC (J14)* | Backup microphone | 3V3, GND, SCK, WS, SD, GND |
| LED STRIP (J18, on the back) | Solder pads for a 5 V WS2812B strip, for example a 3-pin JST SM pigtail. **No fuse.** 1.5 A at most, kept by the firmware | 5V, DATA, GND, as printed |
| GND (J19, J20, both sides) | Bare pads beside the speaker terminals for soldering a ground strap | GND, as printed |
| 5V IN (J11)* | Bench testing only | 5V, GND |

\* Holes only, no header fitted. Pin 1 has the square pad.

The BOOT and RESET buttons are for loading firmware. The **VOL** buttons, - and +, sit right beside BOOT. Press both for mute.

There are no free GPIOs brought out. If you never use the backup microphone, GPIO 22, 23 and 24 are on J14.

## Before you power it

- **Remove R35 before using 5V IN, and don't use 5V IN again once R35 is back.** With R35 in place, 5 V flows backwards into the 20 V supply and can damage U11.
- **Use firmware that protects the board.** [This one](firmware/README.md) is written to. Any other must check that the charger really gives 20 V, and limit volume and LED brightness. All LEDs at full white plus loud audio makes more heat than the board can shed.

The full firmware list and the GPIO map are in [revA_signal_sheets.md](docs/revA_signal_sheets.md).

## Files

| Where | What |
|---|---|
| [ioAmp60W/](ioAmp60W/) | KiCad 10 project. Open `ioAmp60W.kicad_pro` |
| [ioAmp60W/jlcpcb/production_files/](ioAmp60W/jlcpcb/production_files/) | Gerbers, BOM and CPL for JLCPCB |
| [docs/](docs/) | Design notes |
| [firmware/](firmware/) | USB sound card firmware, with install and build scripts |

Design notes:

- [revA_power_review.md](docs/revA_power_review.md): power supply decisions and calculations
- [revA_signal_sheets.md](docs/revA_signal_sheets.md): amps, microcontroller pins, microphone, USB and LEDs
- [revA_layout.md](docs/revA_layout.md): board layout, layers and checks
- [revA_rotations.md](docs/revA_rotations.md): part rotations and positions for JLCPCB
- [revA_verification_checklist.md](docs/revA_verification_checklist.md): checks before ordering, on arrival and on the bench

## Ordering from JLCPCB

1. Upload the three files from `production_files/`.
2. Choose 4 layers, 1.6 mm, stackup **JLC04161H-7628**. The USB lines depend on it.
3. Check the placement preview against [revA_rotations.md](docs/revA_rotations.md).
4. Check stock first, above all TAS2780 (2 per board) and C29: JLCPCB had only 45 and 97 on 30 Dec 2026. Also check the crystal (X1).
5. Ask JLCPCB which RP2354A stepping they ship. It must be A3 or later.

If you change the board, export again with the [KiCad JLCPCB tools](https://github.com/Bouni/kicad-jlcpcb-tools) plugin. Leave "Use global corrections" off, because it deletes this project's rotation rules.

## Credits and license

The microcontroller section comes from Raspberry Pi's RP2350A board design, under the MIT license in [LICENSE.txt](ioAmp60W/LICENSE.txt). Part libraries belong to their makers.
