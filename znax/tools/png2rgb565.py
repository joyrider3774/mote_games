#!/usr/bin/env python3
"""Convert the skin images to raw RGB565 flash data headers.

Every pixel becomes 2 bytes, RGB565 little endian. Transparency is not taken from the
alpha channel, the menu words use RGB565 0x005F (COLOR_TRANSPARENT) as the transparent key.
The arrays are marked PLATFORM_PROGMEM, the game's Platform.h says what that is.

The headers are written in the C form the Mote port compiles: the width and height are
`enum { name = N };` (C only takes a constant expression in a static_assert, which a const
variable is not in C), the data array is `static const` (C, unlike C++, gives a header's const
data external linkage), and the lines end in CRLF, as every file in src/ does.

Only the default skin is converted: it is the only one the Mote build uses (FORCESKIN -1, the
full colour pictures). The original repository's black & white (one bit) and default_4b (four
bit) skins are still in assets/.original/skins, but nothing in src/ is made from them.

Usage: python png2rgb565.py [skins_dir] [images_dir]
defaults to ../assets/.original/skins and ../src/images next to this script
"""
import os
import sys
from PIL import Image

SKIN_PREFIX = {"default": "default"}
#the pictures png2rle565.py owns, which are not written raw as well
RLE_IMAGES = {"background", "highscores", "intro1", "intro2", "titlescreen", "credits", "credits1", "credits2", "fixedtimer1", "fixedtimer2", "go", "highscores1", "highscores2", "play1", "play2", "ready", "relativetimer1", "relativetimer2", "selectgame", "timeover"}
COLOR_TRANSPARENT = 0x005F
#line ending of the headers, the same as the rest of src/
NEWLINE = "\r\n"


def to_rgb565(path):
    img = Image.open(path).convert("RGB")
    rgb = img.tobytes()
    pixels = [((rgb[i] >> 3) << 11) | ((rgb[i + 1] >> 2) << 5) | (rgb[i + 2] >> 3) for i in range(0, len(rgb), 3)]
    return img.width, img.height, pixels


def size_line(name, value):
    """A picture's width or height, as an enum so the static_asserts in C can use it."""
    return "enum { %s = %d }; //an enum so the static_asserts in C can use it" % (name, value)


def write_lines(path, lines):
    """Writes the lines with the line ending src/ uses."""
    with open(path, "w", newline="") as f:
        f.write(NEWLINE.join(lines) + NEWLINE)


def write_header(path, source_name, var, width, height, pixels):
    data = bytearray()
    for p in pixels:
        data += p.to_bytes(2, "little")
    lines = [
        "// Generated from: %s" % source_name,
        "// Format: RGB565_LE",
        "// Original size: %dx%d = %d bytes" % (width, height, len(data)),
        "",
        size_line(var + "_width", width),
        size_line(var + "_height", height),
        "",
        "static const uint8_t %s_data[] PLATFORM_PROGMEM = {" % var,
    ]
    rows = ["    " + ", ".join("0x%02X" % b for b in data[off:off + 16]) for off in range(0, len(data), 16)]
    lines.append(",\n".join(rows))
    lines.append("};")
    write_lines(path, "\n".join(lines).split("\n"))


def convert(src, out, var, skin):
    """Writes the header for one picture into out, returns its width and height."""
    width, height, pixels = to_rgb565(src)
    write_header(out, os.path.basename(src), var, width, height, pixels)
    return width, height


def main():
    here = os.path.dirname(os.path.abspath(__file__))
    skins_dir = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, "..", "assets", ".original", "skins")
    images_dir = sys.argv[2] if len(sys.argv) > 2 else os.path.join(here, "..", "src", "images")
    for skin, prefix in SKIN_PREFIX.items():
        os.makedirs(os.path.join(images_dir, skin), exist_ok=True)
        for png in sorted(os.listdir(os.path.join(skins_dir, skin))):
            #the pictures png2rle565.py stores are not kept raw as well, only the ones it
            #leaves are, or the folder fills with headers nothing includes
            if not png.endswith(".png") or png[:-4] in RLE_IMAGES:
                continue
            name = png[:-4].replace("-", "_")
            out = os.path.join(images_dir, skin, name + "_RGB565_LE.h")
            width, height = convert(os.path.join(skins_dir, skin, png), out, "%s_%s" % (prefix, name), skin)
            print("%-12s %-20s %dx%d" % (skin, png, width, height))


if __name__ == "__main__":
    main()
