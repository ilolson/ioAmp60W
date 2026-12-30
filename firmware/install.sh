#!/usr/bin/env bash
# Installs everything needed to build the ioAmp60W firmware (macOS or Linux).
# Safe to run again: finished steps are skipped.
#
#   ./install.sh               tools needed to build and flash over USB
#   ./install.sh --debug-probe also OpenOCD, for the Raspberry Pi Debug Probe
#
# Everything except the package-manager packages goes in one folder
# (~/.ioamp60w-tools, or $IOAMP_TOOLS). Delete that folder to uninstall.
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
# shellcheck source=versions.sh
source "$HERE/versions.sh"

DEBUG_PROBE=0
for arg in "$@"; do
  case "$arg" in
    --debug-probe) DEBUG_PROBE=1 ;;
    -h|--help) sed -n '2,9p' "${BASH_SOURCE[0]}" | sed 's/^# \{0,1\}//'; exit 0 ;;
    *) echo "Unknown option: $arg (try --help)" >&2; exit 2 ;;
  esac
done

say()  { printf '\n== %s\n' "$*"; }
die()  { printf 'ERROR: %s\n' "$*" >&2; exit 1; }
have() { command -v "$1" >/dev/null 2>&1; }

[[ "$(id -u)" -ne 0 || -n "${CI:-}" ]] || die "Run this as your normal user, not with sudo."

# ---------------------------------------------------------------- packages
OS="$(uname -s)"; ARCH="$(uname -m)"
say "System packages"
case "$OS" in
  Darwin)
    xcode-select -p >/dev/null 2>&1 || {
      xcode-select --install || true
      die "Finish the Xcode Command Line Tools installer, then run this again."
    }
    have brew || die "Homebrew is missing. Install it from https://brew.sh, then run this again."
    pkgs=(cmake ninja libusb pkgconf)
    (( DEBUG_PROBE )) && pkgs+=(open-ocd)
    for p in "${pkgs[@]}"; do
      if brew list --formula "$p" >/dev/null 2>&1; then echo "have $p"; else brew install "$p"; fi
    done
    case "$ARCH" in
      arm64)  HOST=darwin-arm64 ;;
      *) die "Arm's $ARM_GCC_VERSION toolchain has no build for Intel Macs. Set ARM_GCC_VERSION and its checksum in versions.sh." ;;
    esac ;;
  Linux)
    SUDO=""; [[ "$(id -u)" -eq 0 ]] || SUDO=sudo
    if have apt-get; then
      pkgs=(cmake ninja-build git curl xz-utils python3 build-essential pkg-config libusb-1.0-0-dev)
      (( DEBUG_PROBE )) && pkgs+=(openocd)
      $SUDO apt-get update
      $SUDO apt-get install -y "${pkgs[@]}"
    elif have dnf; then
      pkgs=(cmake ninja-build git curl xz python3 gcc gcc-c++ pkgconf-pkg-config libusb1-devel)
      (( DEBUG_PROBE )) && pkgs+=(openocd)
      $SUDO dnf install -y "${pkgs[@]}"
    else
      die "Only apt and dnf are supported. Install cmake, ninja, git, curl, xz, python3, a C++ compiler and libusb yourself, then comment out this check."
    fi
    case "$ARCH" in
      x86_64) HOST=x86_64 ;;
      aarch64|arm64) HOST=aarch64 ;;
      *) die "Unsupported processor: $ARCH" ;;
    esac ;;
  *) die "Unsupported system: $OS. Use macOS, Linux, or WSL on Windows." ;;
esac
mkdir -p "$IOAMP_TOOLS"

# ---------------------------------------------------------------- compiler
say "Arm GNU toolchain $ARM_GCC_VERSION"
if [[ -x "$ARM_GCC_DIR/bin/arm-none-eabi-gcc" ]]; then
  echo "have $ARM_GCC_DIR"
else
  name="arm-gnu-toolchain-$ARM_GCC_VERSION-$HOST-arm-none-eabi.tar.xz"
  sum_var="ARM_GCC_SHA256_${HOST//-/_}"; want="${!sum_var:-}"
  [[ -n "$want" ]] || die "No checksum for $HOST in versions.sh"
  tarball="$IOAMP_TOOLS/$name"
  curl -fL --retry 5 -C - -o "$tarball" \
    "https://developer.arm.com/-/media/Files/downloads/gnu/$ARM_GCC_VERSION/binrel/$name"
  if have shasum; then got="$(shasum -a 256 "$tarball")"; else got="$(sha256sum "$tarball")"; fi
  if [[ "${got%% *}" != "$want" ]]; then
    rm -f "$tarball"; die "Toolchain checksum is wrong. The download was deleted; run this again."
  fi
  rm -rf "$ARM_GCC_DIR.part"; mkdir -p "$ARM_GCC_DIR.part"
  tar -xJf "$tarball" -C "$ARM_GCC_DIR.part" --strip-components=1
  mv "$ARM_GCC_DIR.part" "$ARM_GCC_DIR"
  rm -f "$tarball"
fi

# ---------------------------------------------------------------- SDK
clone() { # url tag dir
  if [[ -d "$3/.git" ]] && [[ "$(git -C "$3" describe --tags --always 2>/dev/null)" == "$2" ]]; then
    echo "have $3"
  else
    rm -rf "$3"
    git -c advice.detachedHead=false clone --quiet --depth 1 --branch "$2" "$1" "$3"
  fi
}
say "Pico SDK $PICO_SDK_VERSION"
clone https://github.com/raspberrypi/pico-sdk.git "$PICO_SDK_VERSION" "$PICO_SDK_PATH"
git -C "$PICO_SDK_PATH" submodule update --init --depth 1 --quiet lib/tinyusb lib/mbedtls

# ---------------------------------------------------------------- picotool
say "picotool $PICOTOOL_VERSION"
if [[ -x "$PICOTOOL_DIR/bin/picotool" ]] && "$PICOTOOL_DIR/bin/picotool" version | grep -q "v$PICOTOOL_VERSION"; then
  echo "have $PICOTOOL_DIR"
else
  src="$IOAMP_TOOLS/picotool-src"
  clone https://github.com/raspberrypi/picotool.git "$PICOTOOL_VERSION" "$src"
  cmake -S "$src" -B "$src/build" -G Ninja -DCMAKE_BUILD_TYPE=Release \
    -DPICO_SDK_PATH="$PICO_SDK_PATH" -DCMAKE_INSTALL_PREFIX="$PICOTOOL_DIR" >/dev/null
  cmake --build "$src/build"
  cmake --install "$src/build" >/dev/null
  rm -rf "$src"
fi

say "Done"
"$ARM_GCC_DIR/bin/arm-none-eabi-gcc" --version | head -1
"$PICOTOOL_DIR/bin/picotool" version
echo "Next: $HERE/build.sh"
