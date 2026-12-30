#!/usr/bin/env bash
# Builds the firmware. Result: build/ioamp60w.uf2 and build/ioamp60w.elf
#   ./build.sh            normal build
#   ./build.sh clean      delete the build folder first
#   OHMS=8 ./build.sh     for 8 ohm speakers (default 4)
set -euo pipefail
HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=versions.sh
source "$HERE/versions.sh"
[[ -x "$ARM_GCC_DIR/bin/arm-none-eabi-gcc" && -d "$PICO_SDK_PATH" && -x "$PICOTOOL_DIR/bin/picotool" ]] ||
  { echo "Tools are missing. Run $HERE/install.sh first." >&2; exit 1; }
[[ "${1:-}" == clean ]] && rm -rf "$HERE/build"
OHMS="${OHMS:-4}"
[[ "$OHMS" =~ ^[0-9]+$ ]] && (( OHMS >= 4 )) || { echo "OHMS must be a whole number, 4 or more." >&2; exit 1; }
cmake -S "$HERE" -B "$HERE/build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DPICO_TOOLCHAIN_PATH="$ARM_GCC_DIR" -Dpicotool_DIR="$PICOTOOL_DIR/lib/cmake/picotool" -DSPEAKER_OHMS="$OHMS"
cmake --build "$HERE/build"
"$ARM_GCC_DIR/bin/arm-none-eabi-size" "$HERE/build/ioamp60w.elf"
echo "Built $HERE/build/ioamp60w.uf2 for $OHMS ohm speakers"
