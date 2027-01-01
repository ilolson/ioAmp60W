# ioAmp60W firmware

Turns the board into a USB sound card: stereo speakers, a microphone, volume buttons and a serial console. It needs no driver on macOS, Linux or Windows 10 and later.

> **Not tested on a board yet.** It builds without warnings, and the tests below pass. Follow [First power-up](#first-power-up).

## Build and load

```bash
./install.sh
./build.sh
./flash.sh
```

- `install.sh` works on macOS (Apple silicon) and on Linux with apt or dnf. It has only been run on macOS. On macOS it needs [Homebrew](https://brew.sh). It puts the compiler, Pico SDK and picotool in `~/.ioamp60w-tools`.
- `build.sh` is for 4 ohm speakers. For 8 ohm use `OHMS=8 ./build.sh`. **Never build for 8 ohm and connect 4 ohm:** the power limit would be too high.
- `flash.sh` needs both USB cables: POWER (20V IN) for power (a 5 V port is enough) and AUDIO for data. Hold BOOT, press RESET, then let go of BOOT. With a Debug Probe on J4, use `./install.sh --debug-probe` once and then `./flash.sh probe`.

## What it does

- **Sound:** 48 kHz, 16 or 24 bit. The computer follows the board's clock. Left is AMP1 (J12), right is AMP2 (J13).
- **Microphone:** 48 kHz, 16 bit, mono.
- **LEDs:** top row is the left level, bottom row the right. Pulsing amber means waiting for 20 V, which only the amps need, pulsing red means a fault.
- **LED strip** on the pads at the back: the same meter, from the middle of the strip outwards. Set `STRIP_LEDS` in [settings.h](src/settings.h) to your number of LEDs (now 60, 0 for none). `strip 30` in the console changes it until the next restart. Use wires of 0.5 mm² or thicker, and no capacitor over 470 µF.
- **VOL buttons:** hold to repeat, both together for mute. They work like a keyboard's volume keys, so they move the computer's own volume. Without a computer they change the board's volume in 2 dB steps.

How it protects the board:

| Risk | What the firmware does |
|---|---|
| Charger doesn't give 20 V | Amps stay off outside 18 to 21.8 V. Once running they stop below 17 V |
| Charger too weak | Reads what the charger agreed to (up to 20 V 5 A) and keeps total power inside it, bass peaks included. If it can't tell, it assumes 20 W |
| Amps draw more than planned | Measures the amp current through the eFuse and turns the power down within a few ms. If the reading is far too low for the speaker power, it limits the speakers to 10 W in all until you type `reset` |
| Too much heat | Limit of 16 W per speaker averaged over a few seconds, less as the amps pass 95 °C. Nonstop, that settles at about 10 W into 4 ohm or 14 W into 8 ohm in a 25 °C room |
| Amp or eFuse fault | Everything off, retry after 2 s. After 5 faults in a minute it stays off until you type `reset`. The eFuse's fault pin counts only after 50 ms: it also goes low for a moment when current flows back from C40 and C41 |
| LEDs | All together capped at 400 mA. On a weak 5 V port less: on basic USB 140 mA with the strip set to 60 LEDs, 200 mA with `strip 0` |
| LED strip, which has no fuse | Capped at 1.5 A, worked out from the colours, not measured. Its power comes off the amps' share of the charger. Dark on basic USB |
| 5 V converter gets hot | Dims the strip from 75 °C, dark at 95 °C, measured beside the converter |
| Firmware hangs | Watchdog restarts the chip within about 0.5 s, which turns the amps off. LEDs hold their last colour until then |

It doesn't know your speakers' power rating. Use speakers that can take 16 W nonstop and bursts of about 30 W. Lowering `AMP_CONTINUOUS_W` lowers the 16 W, not the bursts. That and the other limits are in [settings.h](src/settings.h). The power numbers are calculated, not measured.

## On a 5 V port

Without a 20 V charger the board still starts. USB, console, microphone and LEDs work, the amps stay off. LEDs may glitch on a weak port or long cable.

## Console

Use the USB serial port, or J15 at 115200 baud.

| Command | Does |
|---|---|
| `status` | Power, charger, amp current (not the LEDs), strip limit, temperatures, measured speaker power, faults |
| `vol -20` | Volume in dB, 0 is loudest |
| `mute` | Mute on or off |
| `tone 440` | 2 second test tone at the current volume |
| `led 50` | LED brightness in percent, strip included |
| `strip 60` | Number of LEDs on the strip, 0 for none |
| `off`, `on` | Amps off or on |
| `reset` | Clear faults and try again |
| `bootsel` | Ready for `./flash.sh`, without the buttons |

## First power-up

Use a USB meter in the POWER cable. Unplug and wait 10 s before you solder: C40 and C41 stay charged. Keep the probe clear of TP7 (20 V) when you measure TP50: a slip can destroy the RP2354A. Leave JLCPCB's edge rails on until the board works. The [checklist](../docs/revA_verification_checklist.md) has these steps in more detail.

1. No speakers, no strip. With nothing plugged in, measure the resistance from TP17 (GND) to TP1, TP2, TP3, TP5 and TP7. None may be below 10 ohm. Then remove the links R43 (20 V to the amps), R35 (5 V to the chips) and R36 (5 V to the LEDs). On a plain 5 V port, TP1 and TP2 should read about 5 V, TP3 about 4.9 V and TP4 0 V.
2. Fit R35. TP5 should read 3.3 V, TP21 1.8 V and TP48 1.1 V. TP12, TP25 and TP28 must stay at 0 V.
3. Fit R36, load the firmware, and connect a Debug Probe on J15. The LEDs pulse amber. Type `strip 0`, then `status`.
4. Use a 20 V charger, 45 W or less, with R43 still out. TP2 should read 19 to 21 V and TP4 5.0 V. If you have a scope, check that the 5 V rail stays below 5.3 V during the step to 20 V. If it doesn't, stop: line 4.15 of the checklist says what to do. The amps report faults and lock, because they have no supply yet.
5. Fit R43. The state should say "running", and both amps should show about 20 V and a sensible temperature.
6. Turn off, connect one cheap speaker, set `vol -40`, then `tone 440`. Go up slowly.
7. In `status`, the measured ohms should be close to your speaker's. If they are far off, stop.
8. LED strip: start with a short one and `led 20`. Measure its current while you go up, and compare it with `status`. It must stay under 1.5 A.
9. Before long loud use, check the amp temperatures with both speakers playing.

Pulling the 20 V plug while playing may cause a pop. The supply is gone too fast for the firmware to react.

## Code

| File in `src/` | Job |
|---|---|
| `board.h`, `settings.h` | Pins and clocks. Limits and defaults |
| `main.c` | Start-up. Core 0 does USB, sound and console, core 1 the rest |
| `control.c`, `power_fsm.c` | Power, amps, charger, temperatures. When the amps may run |
| `tas2780.c` | Amp registers, with datasheet pages |
| `audio.c`, `limits.c` | Sound path and volume. Power budget and limiter |
| `pdm.c` | Microphone filter |
| `leds.c`, `led_limit.c` | Level meter, strip and current cap |
| `buttons.c` | Volume buttons |
| `usb_audio.c`, `usb_descriptors.c` | USB sound card and volume keys |
| `tdm.pio`, `mic.pio`, `leds.pio` | Exact signal timing |

`./tests/run.sh` checks the limiter, power steps, amp set-up, LED and strip caps, buttons, thermistor and microphone filter on your computer.

The USB ID (CAFE:4A60) is a test ID. Get your own before selling boards. `usb_host_guess.c` comes from TinyUSB under the MIT license.
