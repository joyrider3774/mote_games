#!/usr/bin/env bash
# Builds the standalone Mote OS firmware (mote_os.uf2) from a Mote checkout, for make_firmware.py.
#
#   tools/build_mote_os.sh <mote checkout> <pico-sdk> <ThumbyOne checkout> <out.uf2>
#
# Built from source rather than taken from the firmware_mote_os.uf2 in the Mote repository: that
# prebuilt file is older than os_main.c's fix of the launcher's catalog (it left the "fragmented" flag
# unset, so the launcher showed DEFRAG on the games and would not start them).
# Mote's display driver includes ThumbyOne's common/lib/thumbyone_panel.h (both panel types of the
# Thumby Color), which Mote does not carry itself, so a ThumbyOne checkout is needed for that header.
# Needs cmake, ninja (or make) and arm-none-eabi-gcc; Pico SDK 2.2.0 is what this was built with.
# The SDK finds picotool on its own, or set picotool_DIR.
set -euo pipefail

if [ $# -ne 4 ]; then
	echo "usage: $0 <mote checkout> <pico-sdk> <ThumbyOne checkout> <out.uf2>" >&2
	exit 2
fi
MOTE=$(cd "$1" && pwd)
SDK=$(cd "$2" && pwd)
T1=$(cd "$3" && pwd)
OUT=$4

GEN=()
command -v ninja >/dev/null 2>&1 && GEN=(-G Ninja)
EXTRA=()
[ -n "${picotool_DIR:-}" ] && EXTRA+=("-Dpicotool_DIR=$picotool_DIR")
[ -n "${PICO_TOOLCHAIN_PATH:-}" ] && EXTRA+=("-DPICO_TOOLCHAIN_PATH=$PICO_TOOLCHAIN_PATH")

cmake "${GEN[@]}" -S "$MOTE/os/device" -B "$MOTE/build_os" \
	-DPICO_SDK_PATH="$SDK" -DCMAKE_BUILD_TYPE=Release \
	-DCMAKE_C_FLAGS="-I$T1/common/lib" "${EXTRA[@]}"
cmake --build "$MOTE/build_os" -j"$(nproc 2>/dev/null || echo 4)"
cp "$MOTE/build_os/mote_os.uf2" "$OUT"
echo "built $OUT"
