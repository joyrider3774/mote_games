#!/usr/bin/env python3
"""Convert the skin images to raw RGB565 flash data headers.

Every pixel becomes 2 bytes, RGB565 little endian. The images have no transparent pixels,
the cars and the lcd font carry the road's grey around them.
The arrays are marked PLATFORM_PROGMEM, the game's Platform.h says what that is.

The headers are written in the C form the Mote port compiles: the width, height and data are
`static const` (C, unlike C++, gives a header's const data external linkage) and the lines end in
CRLF, as every file in src/ does.

Only the default skin is converted: it is the only one the Mote build uses (FORCESKIN -1, the full
colour RGB565 pictures). The original repository's black & white (one bit) and default_4b (four bit)
skins are still in assets/.original/skins but nothing in src/ is made from them.

Usage: python png2rgb565.py [skins_dir] [images_dir]
defaults to ../assets/.original/skins and ../src/images next to this script
"""
import os
import sys
from PIL import Image

SKIN_PREFIX = {"default": "default"}
#line ending of the headers, the same as the rest of src/
NEWLINE = "\r\n"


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
        "static const uint16_t %s_width = %d;" % (var, width),
        "static const uint16_t %s_height = %d;" % (var, height),
        "",
        "static const uint8_t %s_data[] PLATFORM_PROGMEM = {" % var,
    ]
    rows = ["    " + ", ".join("0x%02X" % b for b in data[off:off + 16]) for off in range(0, len(data), 16)]
    lines.append(",\n".join(rows))
    lines.append("};")
    text = "\n".join(lines) + "\n"
    with open(path, "w", newline="") as f:
        f.write(text.replace("\n", NEWLINE))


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
            if not png.endswith(".png"):
                continue
            name = png[:-4].replace("-", "_")
            out = os.path.join(images_dir, skin, name + "_RGB565_LE.h")
            width, height = convert(os.path.join(skins_dir, skin, png), out, "%s_%s" % (prefix, name), skin)
            print("%-12s %-20s %dx%d" % (skin, png, width, height))


if __name__ == "__main__":
    main()
