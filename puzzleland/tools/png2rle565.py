#!/usr/bin/env python3
"""Convert the full screen skin images to run length encoded RGB565 flash data headers.

The raw RGB565 full screen images (32KB each), the stage blocks and the sprites are stored
compressed and drawn with drawImageRLE() in helperfuncs.c; with drawImageRLETransparent() their
COLOR_TRANSPARENT (0xF81F, magenta) pixels are skipped.
The arrays are marked PLATFORM_PROGMEM, the game's Platform.h says what that is. The data is
written `static const` (C gives a file scope const external linkage, C++ did not), and the size as
an `enum` so C accepts it in a constant expression, with LF line endings like the headers in src/.

Stream format, repeated until width * height pixels are produced:
  control byte c
    c & 0x80 : run,     (c & 0x7F) + 1 pixels of the one RGB565 LE pixel that follows
    else     : literal, c + 1 RGB565 LE pixels follow

Usage: python png2rle565.py [skins_dir] [images_dir]
defaults to ../assets/.original/skins and ../src/images next to this script
"""
import os
import sys
from PIL import Image

FULLSCREEN_IMAGES = ["betweenstage", "betweenstagelevel1", "oldman", "paper", "roombackground", "title", "intro"]
OTHER_IMAGES = ["hand", "titleselector", "spaceship", "ryf_smallcloud", "ryf_shadow", "stageclearkader", "ryf_fairy", "ryf_cloud", "optionsselect", "select", "ryf_player", "bridge"]
STAGEBLOCK_IMAGES = ["stageblock1", "stageblock2", "stageblock3", "stageblock4", "stageblock5", "stageblock6", "stageblock7", "stageblock8", "stageblock9", "stageblock10"]
RLE_IMAGES = FULLSCREEN_IMAGES + STAGEBLOCK_IMAGES + OTHER_IMAGES
#The Mote build only uses the default skin (FORCESKIN -1 in defines.h), so only it is converted.
#assets/.original/skins also holds black_white, which the original repository packs one bit a pixel
SKIN_PREFIX = {"default": "default"}
COLOR_TRANSPARENT = 0xF81F
MAX_COUNT = 128
#line endings of the written files, the headers in src/ are LF
NEWLINE = "\n"
#the sizes are enums, a static const is not a constant expression in C
SIZE_LINE = "enum { %s = %d }; //an enum, so it is a constant expression in C as well"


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
        SIZE_LINE % (var + "_width", width),
        SIZE_LINE % (var + "_height", height),
        "",
        "static const uint8_t %s_rle[] PLATFORM_PROGMEM = {" % var,
    ]
    for off in range(0, len(data), 16):
        lines.append("    " + ", ".join("0x%02X" % b for b in data[off:off + 16]) + ",")
    lines.append("};")
    with open(path, "w", newline=NEWLINE) as f:
        f.write("\n".join(lines) + "\n")


def convert(src, out, var, skin):
    """Writes the run length encoded header for one picture into out."""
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
