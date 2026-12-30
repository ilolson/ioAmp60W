#!/usr/bin/env bash
# Puts the firmware on the board.
#   ./flash.sh          over the audio USB port (board must be in BOOTSEL mode,
#                       or type "bootsel" in its console first)
#   ./flash.sh probe    with a Raspberry Pi Debug Probe (port D) on J4
set -euo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=versions.sh
source "$HERE/versions.sh"
[[ -f "$HERE/build/ioamp60w.elf" ]] || { echo "Run ./build.sh first." >&2; exit 1; }
case "${1:-usb}" in
  usb)   "$PICOTOOL_DIR/bin/picotool" load -v -x "$HERE/build/ioamp60w.uf2" ;;
  probe) command -v openocd >/dev/null || { echo "OpenOCD is missing. Run ./install.sh --debug-probe" >&2; exit 1; }
         openocd -f interface/cmsis-dap.cfg -f target/rp2350.cfg -c "adapter speed 5000" \
           -c "program {$HERE/build/ioamp60w.elf} verify reset exit" ;;
  *)     echo "Use: ./flash.sh [usb|probe]" >&2; exit 2 ;;
esac
