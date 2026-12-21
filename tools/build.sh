#!/usr/bin/env bash
# Builds the Mote games of this repository into their device modules, <Name>.mote, and copies them
# into one folder. The same script runs in the GitHub workflow and on a PC (Linux, WSL or an MSYS2
# UCRT64 shell).
#
#   tools/build.sh <mote checkout> <output folder> [game ...]
#
# Without games, every folder that holds a src/game.c is built. Needs python3 (or python), gcc and
# arm-none-eabi-gcc on the PATH. The mote checkout is github.com/austinio7116/mote at the commit the
# workflow pins: its tools/mote does the building, its sdk/ and engine/ headers are the ABI.
set -euo pipefail

if [ $# -lt 2 ]; then
	echo "usage: $0 <mote checkout> <output folder> [game ...]" >&2
	exit 2
fi

MOTE=$(cd "$1" && pwd)
mkdir -p "$2"
OUT=$(cd "$2" && pwd)
shift 2
ROOT=$(cd "$(dirname "$0")/.." && pwd)

PYTHON=python3
command -v "$PYTHON" >/dev/null 2>&1 || PYTHON=python

if [ $# -eq 0 ]; then
	set --
	for d in "$ROOT"/*/; do
		[ -f "$d/src/game.c" ] && set -- "$@" "$(basename "$d")"
	done
fi

for game in "$@"; do
	dir="$ROOT/$game"
	if [ ! -f "$dir/src/game.c" ]; then
		echo "$game: no src/game.c, not a Mote game" >&2
		exit 1
	fi
	echo "::group::$game"
	# a clean build, so nothing left over from an earlier one ends up in the module
	rm -rf "$dir/build"
	"$PYTHON" "$MOTE/tools/mote" build "$dir" --device
	mods=("$dir"/build/*.mote)
	if [ ! -f "${mods[0]}" ]; then
		echo "$game: no .mote was built" >&2
		exit 1
	fi
	cp "${mods[@]}" "$OUT/"
	echo "::endgroup::"
done

ls -l "$OUT"
