#!/usr/bin/env python3
"""Convert the skin images to raw RGB565 flash data headers.

Every pixel becomes 2 bytes, RGB565 little endian. Transparency is not taken from the
alpha channel, the pictures use RGB565 0xF81F (COLOR_TRANSPARENT), magenta (255,0,255), as the
transparent key. The arrays are marked PLATFORM_PROGMEM, the game's Platform.h says what that is.
The data is written `static const` so every C file that includes a header gets its own private
copy of the names (C, unlike C++, gives a file scope const external linkage), and the size as an
`enum` so C accepts it in a constant expression. Files are written with LF line endings, like the
headers in src/.

Usage: python png2rgb565.py [skins_dir] [images_dir]
defaults to ../assets/.original/skins and ../src/images next to this script
"""
import os
import sys
from PIL import Image

from png2rle565 import RLE_IMAGES, SKIN_PREFIX, NEWLINE, SIZE_LINE

COLOR_TRANSPARENT = 0xF81F


def to_rgb565(path):
    img = Image.open(path).convert("RGB")
    rgb = img.tobytes()
    pixels = [((rgb[i] >> 3) << 11) | ((rgb[i + 1] >> 2) << 5) | (rgb[i + 2] >> 3) for i in range(0, len(rgb), 3)]
    return img.width, img.height, pixels


def write_header(path, source_name, var, width, height, pixels):
    data = bytearray()
    for p in pixels:
        data += p.to_bytes(2, "little")
    lines = [
        "// Generated from: %s" % source_name,
        "// Format: RGB565_LE",
        "// Original size: %dx%d = %d bytes" % (width, height, len(data)),
        "",
        SIZE_LINE % (var + "_width", width),
        SIZE_LINE % (var + "_height", height),
        "",
        "static const uint8_t %s_data[] PLATFORM_PROGMEM = {" % var,
    ]
    rows = ["    " + ", ".join("0x%02X" % b for b in data[off:off + 16]) for off in range(0, len(data), 16)]
    lines.append(",\n".join(rows))
    lines.append("};")
    with open(path, "w", newline=NEWLINE) as f:
        f.write("\n".join(lines) + "\n")


def convert(src, out, var, skin):
    """Writes the header for one picture into out."""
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
