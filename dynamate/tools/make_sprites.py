"""Makes the game's pictures (src/Sprites.h and src/Sprites.c): the pieces for the
16x16 field of 8 pixel tiles, the floor, the cursor and the balls of the title.

    python tools/make_sprites.py [--preview out.png]

A copy of dynamate_embedded's tools/make_tiles.py, writing C rather than C++.

The colour skin is made from the Gamebuino AKA version's pictures (assets/aka, from
github.com/joyrider3774/dynamate_aka): its pieces are 15 pixels, a movable one a ball on its own and
a fixed one the same ball in a grey ring. Here a movable piece is its ball made 8 pixels big, every
pixel the average of the ones it covers, and a fixed piece a ring drawn here with the ball made 6
pixels big inside it, so the ball keeps all the pixels it can. Five pieces whose symbol does not
survive being made that small (the two rotate pieces, the first teleporter, the skull and the black
ball) have their symbol drawn again here, pixel by pixel, on the AKA's own ball.

The black & white skin is drawn here, in the Playdate version's style (assets/playdate, from
github.com/joyrider3774/dynamate_playdate): white symbols on black, a fixed piece square and a
movable one round.

Every sheet is 4 bits a pixel with its own colours, 0 see-through, and the black & white skin's
picture of it 2 bits a pixel, as tools/make_sprites.py writes them in RetroTime Embedded.
"""
import os
import sys
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
OUT_DIR = os.path.join(ROOT, "src")
ASSETS = os.path.join(ROOT, "assets", ".original")

# the pieces, in the order the game's table has them, and where they are in the AKA's sheet: the
# fixed piece at that index, the movable one 16 further down
PIECES = ["red", "green", "blue", "black", "yellow", "hori", "vert", "tele1", "tele2", "rotcol",
          "rotcw", "rotccw", "gray", "die"]
AKA_INDEX = {"vert": 3, "hori": 4, "tele1": 5, "tele2": 6, "rotcol": 7, "rotcw": 8, "rotccw": 9,
             "gray": 10, "die": 11, "black": 12, "yellow": 13, "red": 14, "green": 15, "blue": 16}

CLEAR = (0, 0, 0, 0)
W = (240, 240, 240, 255)
D = (30, 30, 34, 255)


def rgb565(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def aka_ball(sheet, name):
    """the movable piece of the AKA's sheet, magenta see-through, cut to what shows"""
    i = AKA_INDEX[name] + 16
    t = sheet.crop((0, i * 15, 15, i * 15 + 15)).convert("RGBA")
    t.putdata([CLEAR if p[:3] == (255, 0, 255) else p for p in t.get_flattened_data()])
    return t.crop(t.getbbox())


def shrink(im, size):
    """made size x size, every pixel the average of the ones it covers; less than half covered is
    see-through"""
    s = im.convert("RGBa").resize((size, size), Image.BOX).convert("RGBA")
    s.putdata([p if p[3] >= 128 else CLEAR for p in s.get_flattened_data()])
    return Image.composite(s.convert("RGB").convert("RGBA"), Image.new("RGBA", s.size, CLEAR), s.split()[3])


def ring():
    """the grey ring of a fixed piece: light above and to the left, dark below and to the right"""
    im = Image.new("RGBA", (8, 8), (150, 150, 160, 255))
    for i in range(8):
        im.putpixel((i, 7), (90, 90, 100, 255))
        im.putpixel((7, i), (90, 90, 100, 255))
    for x in range(1, 7):
        for y in range(1, 7):
            im.putpixel((x, y), (60, 60, 70, 255))
    return im


def put(im, rows, ox, oy, ink):
    for y, row in enumerate(rows):
        for x, c in enumerate(row):
            if c == "#":
                im.putpixel((ox + x, oy + y), ink)
            elif c == "o":
                im.putpixel((ox + x, oy + y), D)


# the symbols drawn again for the colour skin: in dark ink on the AKA's light grey ball, 6x6 on a
# movable piece and 4x4 inside a fixed piece's ring
HAND6 = {
    "rotcw": [".###..", "#...#.", "#..###", "#...#.", "#.....", ".###.."],
    "rotccw": ["..###.", ".#...#", "###..#", ".#...#", ".....#", "..###."],
    "tele1": ["...##.", "..##..", ".####.", "..##..", ".##...", ".#...."],
}
HAND4 = {
    "rotcw": [".##.", "#..#", "#.##", "#..."],
    "rotccw": [".##.", "#..#", "##.#", "...#"],
    "tele1": ["..#.", ".##.", ".##.", ".#.."],
}
SKULL8 = ["..####..", ".######.", ".#o##o#.", ".######.", "..####..", "..#.#.#.", "........", "........"]
SKULL6 = [".####.", "#o##o#", "######", ".####.", ".#.#.#", "......"]


def colour_piece(sheet, name, fixed):
    if name == "die":
        if fixed:
            im = ring()
            put(im, SKULL6, 1, 1, W)
        else:
            im = Image.new("RGBA", (8, 8), CLEAR)
            put(im, SKULL8, 0, 1, W)
        return im
    base = "gray" if name in HAND6 else name
    ball = aka_ball(sheet, base)
    if fixed:
        im = ring()
        b = shrink(ball, 6)
        im.alpha_composite(b, (1, 1))
    else:
        im = shrink(ball, 8)
    if name in HAND6:
        if fixed:
            put(im, HAND4[name], 2, 2, D)
        else:
            put(im, HAND6[name], 1, 1, D)
    if name == "black":
        # darker, and a white highlight, so it is not taken for the grey piece
        px = im.load()
        for y in range(8):
            for x in range(8):
                r, g, b, a = px[x, y]
                inside = (1 <= x <= 6 and 1 <= y <= 6) if fixed else (a > 0)
                if inside and r + g + b < 330:
                    px[x, y] = (max(0, r - 25), max(0, g - 35), max(0, b - 25), 255)
        im.putpixel((2, 2), W)
    return im


# the black & white skin, the Playdate's: a white symbol in a 6x6 area on a black tile
BW_SYM = {
    "vert": ["..##..", ".####.", "..##..", "..##..", ".####.", "..##.."],
    "hori": ["......", ".#..#.", "######", "######", ".#..#.", "......"],
    "tele1": ["###..#", "##..##", "#....#", "##..##", "#..###", "#.####"],
    "tele2": ["...##.", "..##..", ".####.", "..##..", ".##...", ".#...."],
    "rotcol": [".####.", "##....", "##....", "##....", "##....", ".####."],
    "rotcw": [".###..", "#...#.", "#..###", "#...#.", "#.....", ".###.."],
    "rotccw": ["..###.", ".#...#", "###..#", ".#...#", ".....#", "..###."],
    "gray": ["......", "......", "......", "......", "......", "......"],
    "die": [".####.", "#.##.#", "######", ".####.", ".#..#.", "......"],
    "black": [".####.", "######", "######", "######", "######", ".####."],
    "yellow": [".#..#.", "######", ".#..#.", ".#..#.", "######", ".#..#."],
    "red": ["#####.", "....#.", ".####.", "....#.", "....#.", "#####."],
    "green": ["..#...", ".##...", "..#...", "..#...", "..#...", ".###.."],
    "blue": [".###..", "#...#.", "...#..", "..#...", ".#....", "#####."],
}


def bw_piece(name, fixed):
    im = Image.new("RGBA", (8, 8), (0, 0, 0, 255))
    if not fixed:
        # a movable piece is round: its corners see-through
        for x, y in [(0, 0), (1, 0), (0, 1), (7, 0), (6, 0), (7, 1), (0, 7), (1, 7), (0, 6), (7, 7), (6, 7), (7, 6)]:
            im.putpixel((x, y), CLEAR)
    put(im, BW_SYM[name], 1, 1, (255, 255, 255, 255))
    return im


def cursor_frames(bw):
    """corners around the tile, black on the outside and white inside them, which shows on the floor and
    on a piece alike, and a second frame without them to blink"""
    im = Image.new("RGBA", (8, 8), CLEAR)
    outer = [(0, 0), (1, 0), (2, 0), (0, 1), (0, 2)]
    inner = [(1, 1), (2, 1), (1, 2)]
    for pts, ink in ((outer, (0, 0, 0, 255)), (inner, (255, 255, 255, 255))):
        for (x, y) in pts:
            for (mx, my) in ((x, y), (7 - x, y), (x, 7 - y), (7 - x, 7 - y)):
                im.putpixel((mx, my), ink)
    return [im, Image.new("RGBA", (8, 8), CLEAR)]


def quantize(frames, colors=15):
    w, h = frames[0].size
    opaque = [p[:3] for f in frames for p in f.get_flattened_data() if p[3] >= 128]
    unique = list(dict.fromkeys(opaque)) or [(0, 0, 0)]
    if len(unique) <= colors:
        palette = unique
    else:
        sample = Image.new("RGB", (len(opaque), 1))
        sample.putdata(opaque)
        q = sample.quantize(colors=colors, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
        pal = q.getpalette()[:colors * 3]
        palette = list(dict.fromkeys(tuple(pal[i * 3:i * 3 + 3]) for i in range(colors)))
    near = lambda c: min(range(len(palette)), key=lambda i: sum((a - b) ** 2 for a, b in zip(palette[i], c)))
    cache = {}
    out = []
    for f in frames:
        idx = []
        for p in f.get_flattened_data():
            if p[3] < 128:
                idx.append(0)
            else:
                if p[:3] not in cache:
                    cache[p[:3]] = near(p[:3]) + 1
                idx.append(cache[p[:3]])
        out.append(idx)
    return palette, out


def pack4(indexed, w, h):
    row = (w + 1) // 2
    data = []
    for idx in indexed:
        for y in range(h):
            for x in range(0, row * 2, 2):
                a = idx[y * w + x] if x < w else 0
                b = idx[y * w + x + 1] if x + 1 < w else 0
                data.append((a << 4) | b)
    return data


def pack2(frames):
    w, h = frames[0].size
    row = (w + 3) // 4
    data = []
    for f in frames:
        px = list(f.get_flattened_data())
        idx = [0 if a < 128 else (2 if (r + g + b) >= 384 else 1) for r, g, b, a in px]
        for y in range(h):
            for x in range(0, row * 4, 4):
                v = 0
                for k in range(4):
                    v = (v << 2) | (idx[y * w + x + k] if x + k < w else 0)
                data.append(v)
    return data


def main():
    aka = Image.open(os.path.join(ASSETS, "aka", "pieces.png")).convert("RGB")
    bg = Image.open(os.path.join(ASSETS, "aka", "background.png")).convert("RGB")
    sheets = []
    for name in PIECES:
        sheets.append(("sprPiece_" + name, [colour_piece(aka, name, True), colour_piece(aka, name, False)],
                       [bw_piece(name, True), bw_piece(name, False)]))
    # the floor: a 16x16 piece of the AKA's sand, made from 30x30 of it so it keeps its grain
    floor = bg.crop((60, 60, 90, 90)).resize((16, 16), Image.BOX).convert("RGBA")
    sheets.append(("sprFloor", [floor], [Image.new("RGBA", (16, 16), (255, 255, 255, 255))]))
    sheets.append(("sprCursor", cursor_frames(False), cursor_frames(True)))
    # the three balls of the title, the AKA's red, green and blue, 14 pixels
    balls = [shrink(aka_ball(aka, n), 14) for n in ("red", "green", "blue")]
    sheets.append(("sprBall", balls, None))

    h = ["#ifndef SPRITES_H", "#define SPRITES_H", "",
         "//Made by tools/make_sprites.py, do not edit", "", '#include "Gfx.h"', ""]
    c = ['#include <stdint.h>', '#include <stddef.h>', '#include "Platform.h"', '#include "Sprites.h"', "",
         "//Made by tools/make_sprites.py, do not edit", "",
         "//a sheet's black & white picture, only when that skin is in the build (BLACKWHITE_SKIN in Defines.h)",
         "#if BLACKWHITE_SKIN", "#define BW_TWIN(sheet) (sheet)", "#else", "#define BW_TWIN(sheet) NULL", "#endif", ""]
    total = 0
    shown = []
    for name, frames, bw in sheets:
        w, hh = frames[0].size
        palette, indexed = quantize(frames)
        data = pack4(indexed, w, hh)
        pal = [rgb565(*p) for p in palette]
        c.append("static const uint16_t %s_pal[%d] PLATFORM_PROGMEM = { %s };" % (name, len(pal), ", ".join("0x%04X" % v for v in pal)))
        c.append("static const uint8_t %s_px[%d] PLATFORM_PROGMEM = {" % (name, len(data)))
        for i in range(0, len(data), 16):
            c.append("\t" + ", ".join("0x%02X" % v for v in data[i:i + 16]) + ",")
        c.append("};")
        twin = "NULL"
        if bw:
            bdata = pack2(bw)
            c.append("#if BLACKWHITE_SKIN")
            c.append("static const uint16_t %s_bw_pal[2] PLATFORM_PROGMEM = { 0x0000, 0xFFFF };" % name)
            c.append("static const uint8_t %s_bw_px[%d] PLATFORM_PROGMEM = {" % (name, len(bdata)))
            for i in range(0, len(bdata), 16):
                c.append("\t" + ", ".join("0x%02X" % v for v in bdata[i:i + 16]) + ",")
            c.append("};")
            c.append("static const GfxSheet %s_bw = { %d, %d, %d, 2, 2, %s_bw_pal, %s_bw_px, NULL };" % (name, w, hh, len(bw), name, name))
            c.append("#endif")
            twin = "BW_TWIN(&%s_bw)" % name
            total += len(bdata) + 4
            shown += bw + [None]
        c.append("const GfxSheet %s = { %d, %d, %d, %d, 4, %s_pal, %s_px, %s };" % (name, w, hh, len(frames), len(pal), name, name, twin))
        c.append("")
        h.append("extern const GfxSheet %s; //%dx%d, %d frame%s" % (name, w, hh, len(frames), "" if len(frames) == 1 else "s"))
        total += len(data) + 2 * len(pal)
        for idx in indexed:
            im = Image.new("RGBA", (w, hh), CLEAR)
            im.putdata([CLEAR if i == 0 else tuple(palette[i - 1]) + (255,) for i in idx])
            shown.append(im)
        shown.append(None)
    h += ["", "#endif", ""]
    open(os.path.join(OUT_DIR, "Sprites.h"), "w", newline="\n").write("\n".join(h))
    open(os.path.join(OUT_DIR, "Sprites.c"), "w", newline="\n").write("\n".join(c))
    print("%d bytes of pictures" % total)

    if "--preview" in sys.argv:
        z = 5
        out = Image.new("RGBA", (700, 1400), (120, 90, 120, 255))
        x = y = 4
        rowh = 0
        for im in shown:
            if im is None:
                x += 8
                continue
            big = im.resize((im.width * z, im.height * z), Image.NEAREST)
            if x + big.width > 696:
                x = 4
                y += rowh + 6
                rowh = 0
            out.alpha_composite(big, (x, y))
            x += big.width + 4
            rowh = max(rowh, big.height)
        out.crop((0, 0, 700, y + rowh + 4)).save(sys.argv[sys.argv.index("--preview") + 1])


if __name__ == "__main__":
    main()
