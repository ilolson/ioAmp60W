# Tool versions and locations. Sourced by install.sh, build.sh and flash.sh.
IOAMP_TOOLS="${IOAMP_TOOLS:-$HOME/.ioamp60w-tools}"

PICO_SDK_VERSION=2.3.1
PICOTOOL_VERSION=2.3.1
ARM_GCC_VERSION=14.2.rel1

# Published by Arm next to each download (.sha256asc)
ARM_GCC_SHA256_darwin_arm64=c7c78ffab9bebfce91d99d3c24da6bf4b81c01e16cf551eb2ff9f25b9e0a3818
ARM_GCC_SHA256_x86_64=62a63b981fe391a9cbad7ef51b17e49aeaa3e7b0d029b36ca1e9c3b2a9b78823
ARM_GCC_SHA256_aarch64=87330bab085dd8749d4ed0ad633674b9dc48b237b61069e3b481abd364d0a684

ARM_GCC_DIR="$IOAMP_TOOLS/arm-gcc-$ARM_GCC_VERSION"
PICOTOOL_DIR="$IOAMP_TOOLS/picotool-$PICOTOOL_VERSION"
export PICO_SDK_PATH="$IOAMP_TOOLS/pico-sdk-$PICO_SDK_VERSION"
