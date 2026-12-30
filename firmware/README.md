# ioAmp60W firmware

Turns the board into a USB sound card: stereo speakers, a microphone and a serial console. It needs no driver on macOS, Linux or Windows 10 and later.

> **Not tested on a board yet.** It builds without warnings, and the tests below pass. Follow [First power-up](#first-power-up).

## Build and load

```bash
./install.sh
./build.sh
./flash.sh
```

- `install.sh` works on macOS (Apple silicon) and on Linux with apt or dnf. It has only been run on macOS. On macOS it needs [Homebrew](https://brew.sh). It puts the compiler, Pico SDK and picotool in `~/.ioamp60w-tools`.
- `build.sh` is for 4 ohm speakers. For 8 ohm use `OHMS=8 ./build.sh`. **Never build for 8 ohm and connect 4 ohm:** the power limit would be too high.
- `flash.sh` needs both USB cables: 20V IN for power (a 5 V port is enough) and AUDIO for data. Hold BOOT, press RESET, then let go of BOOT. With a Debug Probe on J4, use `./install.sh --debug-probe` once and then `./flash.sh probe`.

## What it does

- **Sound:** 48 kHz, 16 or 24 bit. The computer follows the board's clock. Left is AMP1 (J12), right is AMP2 (J13).
- **Microphone:** 48 kHz, 16 bit, mono.
- **LEDs:** top row is the left level, bottom row the right. Pulsing amber means waiting for 20 V, which only the amps need, pulsing red means a fault.

How it protects the board:

| Risk | What the firmware does |
|---|---|
| Charger doesn't give 20 V | Amps stay off outside 18.5 to 21.8 V. Once running they stop below 17 V |
| Charger too weak | Reads what the charger agreed to (up to 20 V 5 A) and keeps total power inside it, bass peaks included. If it can't tell, it assumes 20 W |
| Amps draw more than planned | Measures the amp current through the eFuse and turns the power down within a few ms |
| Too much heat | Limit of 16 W per speaker averaged over a few seconds, less as the amps pass 95 °C |
| Amp or eFuse fault | Everything off, retry after 2 s. After 5 faults in a minute it stays off until you type `reset` |
| LEDs | All together capped at 400 mA. On a weak 5 V port less, about 200 mA on basic USB |
| Firmware hangs | Watchdog restarts the chip after 0.5 s, which turns the amps off |

It doesn't know your speakers' power rating. Use speakers that can take 16 W nonstop and bursts of about 30 W. Lowering `AMP_CONTINUOUS_W` lowers the 16 W, not the bursts. That and the other limits are in [settings.h](src/settings.h). The power numbers are calculated, not measured.

## On a 5 V port

Without a 20 V charger the board still starts. USB, console, microphone and LEDs work, the amps stay off. LEDs may glitch on a weak port or long cable.

## Console

Use the USB serial port, or J15 at 115200 baud.

| Command | Does |
|---|---|
| `status` | Power, charger, amp current (not the LEDs), temperatures, measured speaker power, faults |
| `vol -20` | Volume in dB, 0 is loudest |
| `mute` | Mute on or off |
| `tone 440` | 2 second test tone at the current volume |
| `led 50` | LED brightness in percent |
| `off`, `on` | Amps off or on |
| `reset` | Clear faults and try again |
| `bootsel` | Ready for `./flash.sh`, without the buttons |

## First power-up

1. No speakers. Connect 20V IN and a Debug Probe on J15. Start on a 5 V port and type `status`, then use the 20 V charger: the 20 V rail and charger lines should match it. If you have a scope, check that the 5 V rail stays below 5.3 V while the charger steps up to 20 V.
2. Check the state says "running", and that both amps show about 20 V and a sensible temperature.
3. Turn off, connect one cheap speaker, set `vol -40`, then `tone 440`. Go up slowly.
4. In `status`, the measured ohms should be close to your speaker's. If they are far off, stop.
5. Before long loud use, check the amp temperatures with both speakers playing.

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
| `leds.c`, `led_limit.c` | Level meter and current cap |
| `usb_audio.c`, `usb_descriptors.c` | USB sound card |
| `tdm.pio`, `mic.pio`, `leds.pio` | Exact signal timing |

`./tests/run.sh` checks the limiter, power steps, amp set-up, LED cap and microphone filter on your computer.

The USB ID (CAFE:4A60) is a test ID. Get your own before selling boards. `usb_host_guess.c` comes from TinyUSB under the MIT license.
