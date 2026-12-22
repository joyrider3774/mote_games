#!/usr/bin/env python3
"""Convert the full screen skin images to run length encoded RGB565 flash data headers.

The raw RGB565 full screen images (32KB each) are stored compressed and drawn with drawImageRLE()
in helperfuncs.c. The menu words and the ready, go and time over overlays are compressed as well,
with drawImageRLETransparent() their COLOR_TRANSPARENT (0x005F) pixels are skipped.
The arrays are marked PLATFORM_PROGMEM, the game's Platform.h says what that is.

Stream format, repeated until width * height pixels are produced:
  control byte c
    c & 0x80 : run,     (c & 0x7F) + 1 pixels of the one RGB565 LE pixel that follows
    else     : literal, c + 1 RGB565 LE pixels follow

The headers are written in the C form the Mote port compiles, the same as png2rgb565.py's:
`enum { name = N };` for the width and height, a `static const` array, CRLF line endings.
Only the default skin is converted, the one the Mote build uses.

Usage: python png2rle565.py [skins_dir] [images_dir]
defaults to ../assets/.original/skins and ../src/images next to this script
"""
import os
import sys
from PIL import Image

#leave no __pycache__ behind in tools/
sys.dont_write_bytecode = True
from png2rgb565 import size_line, write_lines  # noqa: E402

FULLSCREEN_IMAGES = ["background", "highscores", "intro1", "intro2", "titlescreen"]
WORD_IMAGES = ["credits", "credits1", "credits2", "fixedtimer1", "fixedtimer2", "go", "highscores1", "highscores2",
               "play1", "play2", "ready", "relativetimer1", "relativetimer2", "selectgame", "timeover"]
RLE_IMAGES = FULLSCREEN_IMAGES + WORD_IMAGES
SKIN_PREFIX = {"default": "default"}
COLOR_TRANSPARENT = 0x005F
MAX_COUNT = 128


def to_rgb565(path):
    img = Image.open(path).convert("RGB")
    rgb = img.tobytes()
    pixels = [((rgb[i] >> 3) << 11) | ((rgb[i + 1] >> 2) << 5) | (rgb[i + 2] >> 3) for i in range(0, len(rgb), 3)]
    return img.width, img.height, pixels


def rle_encode(pixels):
    out = bytearray()
    literal = []

    def flush_literal():
        while literal:
            chunk = literal[:MAX_COUNT]
            del literal[:MAX_COUNT]
            out.append(len(chunk) - 1)
            for p in chunk:
                out.extend(p.to_bytes(2, "little"))

    i = 0
    while i < len(pixels):
        run = 1
        while i + run < len(pixels) and run < MAX_COUNT and pixels[i + run] == pixels[i]:
            run += 1
        if run >= 2:
            flush_literal()
            out.append(0x80 | (run - 1))
            out += pixels[i].to_bytes(2, "little")
        else:
            literal.append(pixels[i])
        i += run
    flush_literal()
    return bytes(out)


def rle_decode(data, count):
    pixels = []
    i = 0
    while len(pixels) < count:
        c = data[i]
        n = (c & 0x7F) + 1
        i += 1
        if c & 0x80:
            pixels += [int.from_bytes(data[i:i + 2], "little")] * n
            i += 2
        else:
            pixels += [int.from_bytes(data[i + k * 2:i + k * 2 + 2], "little") for k in range(n)]
            i += n * 2
    return pixels


def write_header(path, source_name, var, width, height, data):
    lines = [
        "// Generated from: %s by tools/png2rle565.py" % source_name,
        "// Format: RGB565_LE, run length encoded, draw with drawImageRLE() or drawImageRLETransparent()",
        "// Original size: %dx%d = %d bytes, encoded: %d bytes" % (width, height, width * height * 2, len(data)),
        "",
        size_line(var + "_width", width),
        size_line(var + "_height", height),
        "",
        "static const uint8_t %s_rle[] PLATFORM_PROGMEM = {" % var,
    ]
    for off in range(0, len(data), 16):
        lines.append("    " + ", ".join("0x%02X" % b for b in data[off:off + 16]) + ",")
    lines.append("};")
    write_lines(path, lines)


def convert(src, out, var, skin):
    """Writes the header for one run length encoded picture into out."""
    width, height, pixels = to_rgb565(src)
    data = rle_encode(pixels)
    #never write something that does not decode back to the picture
    assert rle_decode(data, len(pixels)) == pixels, src
    write_header(out, os.path.basename(src), var, width, height, data)
    return width, height, len(data)


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    skins_dir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, "..", "assets", ".original", "skins")
    images_dir = sys.argv[2] if len(sys.argv) > 2 else os.path.join(here, "..", "src", "images")
    for skin, prefix in SKIN_PREFIX.items():
        os.makedirs(os.path.join(images_dir, skin), exist_ok=True)
        for name in RLE_IMAGES:
            out = os.path.join(images_dir, skin, name + "_RLE565.h")
            width, height, encoded = convert(os.path.join(skins_dir, skin, name + ".png"), out,
                                             "%s_%s" % (prefix, name), skin)
            print("%-12s %-12s %6d -> %6d bytes" % (skin, name, width * height * 2, encoded))


if __name__ == "__main__":
    main()
