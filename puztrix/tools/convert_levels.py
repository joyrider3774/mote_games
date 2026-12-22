#!/usr/bin/env python3
"""Convert assets/.original/levels/levels.dat to the flash data header the game includes.

  assets/.original/levels/levels.dat -> src/levels.h

levels.dat holds the levels one after the other, every level is
  1 byte                   the number of moves for the level
  NrOfRows * NrOfCols bytes the block types, row by row (0 = empty)

The array is marked PLATFORM_PROGMEM and is read one byte at a time with
PLATFORM_READ_BYTE, so a level is never copied as a whole into memory. It is written
`static const` (C gives a file scope const external linkage, C++ did not), with CRLF line endings
like the other generated headers in src/.

Usage:
  python convert_levels.py                       convert, overwriting src/levels.h
  python convert_levels.py --verify              convert into a temporary file and compare with
                                                 src/levels.h, nothing is written
  python convert_levels.py [levels.dat] [levels.h]   other input / output files
"""
import argparse
import filecmp
import os
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, "..")
DEFAULT_IN = os.path.join(ROOT, "assets", ".original", "levels", "levels.dat")
DEFAULT_OUT = os.path.join(ROOT, "src", "levels.h")
NEWLINE = "\r\n"

NR_OF_ROWS = 12
NR_OF_COLS = 10
LEVEL_SIZE = NR_OF_ROWS * NR_OF_COLS + 1


def convert(src, dst, quiet=False):
    with open(src, "rb") as f:
        data = f.read()
    if not data or len(data) % LEVEL_SIZE != 0:
        sys.exit("%s: size %d is not a multiple of the level size %d" % (src, len(data), LEVEL_SIZE))
    count = len(data) // LEVEL_SIZE

    lines = [
        "// Generated from: %s by tools/convert_levels.py, do not edit" % os.path.basename(src),
        "// %d levels of %d bytes: moves, then %dx%d block types row by row" % (count, LEVEL_SIZE, NR_OF_COLS, NR_OF_ROWS),
        "// Read with PLATFORM_READ_BYTE, see Platform.h",
        "",
        "#ifndef LEVELS_H",
        "#define LEVELS_H",
        "",
        "#define LEVELS_COUNT %d" % count,
        "#define LEVELS_LEVEL_SIZE %d" % LEVEL_SIZE,
        "",
        "static const uint8_t levels_data[] PLATFORM_PROGMEM = {",
    ]
    for i in range(count):
        level = data[i * LEVEL_SIZE:(i + 1) * LEVEL_SIZE]
        lines.append("    // level %d" % (i + 1))
        lines.append("    %d," % level[0])
        for y in range(NR_OF_ROWS):
            row = level[1 + y * NR_OF_COLS:1 + (y + 1) * NR_OF_COLS]
            lines.append("    " + ", ".join(str(b) for b in row) + ",")
    lines += ["};", "", "#endif", ""]

    with open(dst, "w", newline=NEWLINE) as f:
        f.write("\n".join(lines))
    if not quiet:
        print("%s -> %s (%d levels)" % (os.path.relpath(src, ROOT), os.path.relpath(dst, ROOT), count))
    return count


def main():
    parser = argparse.ArgumentParser(description="Convert levels.dat to src/levels.h")
    parser.add_argument("--verify", action="store_true", help="compare with the current header, write nothing")
    parser.add_argument("src", nargs="?", default=DEFAULT_IN)
    parser.add_argument("dst", nargs="?", default=DEFAULT_OUT)
    args = parser.parse_args()
    if not args.verify:
        convert(args.src, args.dst)
        return 0
    with tempfile.TemporaryDirectory() as tmp:
        out = os.path.join(tmp, "levels.h")
        count = convert(args.src, out, quiet=True)
        same = os.path.exists(args.dst) and filecmp.cmp(out, args.dst, shallow=False)
    print("%s: %d levels, %s" % (os.path.basename(args.dst), count, "identical" if same else "DIFFERS"))
    print("everything matches" if same else "there are differences")
    return 0 if same else 1


if __name__ == "__main__":
    sys.exit(main())
