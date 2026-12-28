"""Makes the game's pictures (src/Sprites.h and src/Sprites.c): the board's squares and
pieces, the marks drawn over them and the wood of the menus.

    python tools/make_sprites.py [--preview out.png]

A copy of checkers_embedded's tools/make_tiles.py, writing C rather than C++.

The colour skin is made from the Playdate version's colour pictures (assets/color, from
github.com/joyrider3774/checkers_playdate, Source/Source1/graphics): its squares and pieces are 30 pixels,
here 16, every pixel the average of the ones it covers. A piece is drawn on its own dark square, so it is a
whole tile. The wood is a strip of its title screen.

The black & white skin is drawn here, in the style of the Playdate version's own pictures (assets/playdate):
a white piece white with a black edge, a black one black, both on a dark square of black and white pixels,
and a king's crown in the other colour.

Every sheet is 4 bits a pixel with its own colours, 0 see-through, and the black & white skin's picture of
it 2 bits a pixel, as tools/make_sprites.py writes them in RetroTime Embedded.
"""
import os
import sys
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
OUT_DIR = os.path.join(ROOT, "src")
ASSETS = os.path.join(ROOT, "assets", ".original")

CLEAR = (0, 0, 0, 0)
W = (255, 255, 255, 255)
B = (0, 0, 0, 255)
T = 16


def colour(name):
    return Image.open(os.path.join(ASSETS, "color", name + ".png")).convert("RGBA")


def shrink(im, size=T):
    """size x size, every pixel the average of the ones it covers; less than half covered is see-through"""
    s = im.convert("RGBa").resize((size, size), Image.BOX).convert("RGBA")
    s.putdata([p if p[3] >= 128 else CLEAR for p in s.get_flattened_data()])
    return Image.composite(s.convert("RGB").convert("RGBA"), Image.new("RGBA", s.size, CLEAR), s.split()[3])


def put(im, rows, x0, y0, ink):
    for y, row in enumerate(rows):
        for x, c in enumerate(row):
            if c == "#":
                im.putpixel((x0 + x, y0 + y), ink)


# ---------------------------------------------------------------- the colour skin

def board_colour():
    """the light square, the dark square and the four pieces on a dark square. The kings' crowns do not
    survive being made this small, so they are drawn again over them, darker on the white king and lighter
    on the black one"""
    frames = [shrink(colour(n)) for n in ("white", "black", "blue", "blueking", "red", "redking")]
    put(frames[3], CROWN, 4, 5, (96, 96, 96, 255))
    put(frames[5], CROWN, 4, 5, (200, 200, 200, 255))
    return frames


def ring(im, inset, ink):
    """a square ring inset pixels in from the tile's edge"""
    for i in range(inset, T - inset):
        for (x, y) in ((i, inset), (i, T - 1 - inset), (inset, i), (T - 1 - inset, i)):
            im.putpixel((x, y), ink)


def marks_colour():
    """the cursor, the piece picked (inside the cursor, so both show on the same square), a square it can
    go to and the computer's last move"""
    green, edge, gold = (110, 200, 120, 255), (20, 60, 24, 255), (255, 200, 40, 255)
    cursor = Image.new("RGBA", (T, T), CLEAR)
    ring(cursor, 0, edge)
    ring(cursor, 1, green)
    picked = Image.new("RGBA", (T, T), CLEAR)
    ring(picked, 2, gold)
    ring(picked, 3, edge)
    target = Image.new("RGBA", (T, T), CLEAR)
    put(target, ["..####..", ".######.", "########", "########", "########", "########", ".######.", "..####.."], 4, 4, edge)
    put(target, ["..##..", ".####.", "######", "######", ".####.", "..##.."], 5, 5, green)
    last = Image.new("RGBA", (T, T), CLEAR)
    for k in range(4):
        for (x, y) in ((k, 0), (0, k), (T - 1 - k, 0), (T - 1, k), (k, T - 1), (0, T - 1 - k), (T - 1 - k, T - 1), (T - 1, T - 1 - k)):
            last.putpixel((x, y), gold)
    return [cursor, picked, target, last]


def wood_colour():
    """a 32x32 piece of the title screen's wood that repeats without a seam: the renderer takes pictures 32
    pixels wide at most. Each half is blended into the other towards the edges, so the left edge follows
    on from the right one and the top from the bottom, and the last row is darker, where one plank meets
    the next"""
    im = Image.open(os.path.join(ASSETS, "color", "titlescreen.png")).convert("RGB")
    src = im.crop((40, 120, 104, 184)).resize((32, 32), Image.BOX)
    a = src.load()
    out = Image.new("RGBA", (32, 32))
    px = out.load()
    for y in range(32):
        for x in range(32):
            # the weight of the pixel itself: 1 in the middle, 1/2 at the edges, the rest from 16 across
            wx = 0.5 + abs(x - 15.5) / 31.0
            wx = 1.0 - (wx - 0.5)
            p, q = a[x, y], a[(x + 16) % 32, y]
            px[x, y] = tuple(int(p[i] * wx + q[i] * (1 - wx)) for i in range(3)) + (255,)
    tmp = out.copy().load()
    for y in range(32):
        for x in range(32):
            wy = 1.0 - abs(y - 15.5) / 31.0
            p, q = tmp[x, y], tmp[x, (y + 16) % 32]
            px[x, y] = tuple(int(p[i] * wy + q[i] * (1 - wy)) for i in range(3)) + (255,)
    for x in range(32):
        r, g, b, _ = px[x, 31]
        px[x, 31] = (r * 55 // 100, g * 55 // 100, b * 55 // 100, 255)
    return [out]


# ---------------------------------------------------------------- the black & white skin

def dark_square():
    im = Image.new("RGBA", (T, T), W)
    for y in range(T):
        for x in range(T):
            if (x + y) & 1:
                im.putpixel((x, y), B)
    return im


OCTAGON = ["...######...", "..########..", ".##########.", "############", "############", "############",
           "############", "############", "############", ".##########.", "..########..", "...######..."]
CROWN = ["#..#..#", "#..#..#", "##.#.##", "#######", "#######", ".#####."]


def bw_piece(white, king):
    """the piece 12 pixels across with a 1 pixel edge of the other colour, the dark square showing round it"""
    im = dark_square()
    put(im, OCTAGON, 2, 2, B if white else W)
    inner = [r[1:-1] for r in OCTAGON[1:-1]]
    put(im, inner, 3, 3, W if white else B)
    if king:
        put(im, CROWN, 4, 5, B if white else W)
    return im


def board_bw():
    return [Image.new("RGBA", (T, T), W), dark_square(),
            bw_piece(True, False), bw_piece(True, True), bw_piece(False, False), bw_piece(False, True)]


def marks_bw():
    """the colour skin's marks in black and white: a double edge, black outside and white inside, shows on
    the white squares and on the dark ones alike; the piece picked inside the cursor"""
    cursor = Image.new("RGBA", (T, T), CLEAR)
    ring(cursor, 0, B)
    ring(cursor, 1, W)
    picked = Image.new("RGBA", (T, T), CLEAR)
    ring(picked, 2, B)
    ring(picked, 3, W)
    target = Image.new("RGBA", (T, T), CLEAR)
    put(target, ["..####..", ".######.", "########", "########", "########", "########", ".######.", "..####.."], 4, 4, B)
    put(target, ["..##..", ".####.", "######", "######", ".####.", "..##.."], 5, 5, W)
    last = Image.new("RGBA", (T, T), CLEAR)
    for k in range(5):
        for (x, y) in ((k, 0), (0, k), (T - 1 - k, 0), (T - 1, k), (k, T - 1), (0, T - 1 - k), (T - 1 - k, T - 1), (T - 1, T - 1 - k)):
            last.putpixel((x, y), W)
        for (x, y) in ((k, 1), (1, k), (T - 1 - k, 1), (T - 2, k), (k, T - 2), (1, T - 1 - k), (T - 1 - k, T - 2), (T - 2, T - 1 - k)):
            if k >= 1:
                last.putpixel((x, y), B)
    return [cursor, picked, target, last]


# ---------------------------------------------------------------- writing them out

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


def rgb565(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def main():
    sheets = [("sprBoard", board_colour(), board_bw()),
              ("sprMarks", marks_colour(), marks_bw()),
              ("sprWood", wood_colour(), None)]
    h = ["#ifndef SPRITES_H", "#define SPRITES_H", "", "//Made by tools/make_sprites.py, do not edit", "",
         '#include "Gfx.h"', ""]
    c = ["#include <stdint.h>", "#include <stddef.h>", '#include "Platform.h"', '#include "Sprites.h"', "",
         "//Made by tools/make_sprites.py, do not edit", "",
         "//a sheet's black & white picture, only when that skin is in the build (BLACKWHITE_SKIN in Defines.h)",
         "#if BLACKWHITE_SKIN", "#define BW_TWIN(sheet) (sheet)", "#else", "#define BW_TWIN(sheet) NULL", "#endif", ""]
    total = 0

    def table(cname, ctype, values, per):
        c.append("static const %s %s[%d] PLATFORM_PROGMEM = {" % (ctype, cname, len(values)))
        for i in range(0, len(values), per):
            c.append("\t" + ", ".join(values[i:i + per]) + ",")
        c.append("};")

    for name, frames, bw in sheets:
        w, hh = frames[0].size
        #the renderer unpacks a row of a picture into 32 pixels (GFX_MAX_SHEET_W in Gfx.cpp)
        if w > 32:
            sys.exit("%s is %d pixels wide, the renderer takes 32 at most" % (name, w))
        palette, idx = quantize(frames)
        data = pack4(idx, w, hh)
        total += len(data) + len(palette) * 2
        h.append("extern const GfxSheet %s; //%dx%d, %d frame%s" % (name, w, hh, len(frames), "" if len(frames) == 1 else "s"))
        table(name + "_pal", "uint16_t", ["0x%04X" % rgb565(*p) for p in palette], 12)
        table(name + "_px", "uint8_t", ["0x%02X" % v for v in data], 24)
        twin = "NULL"
        if bw:
            d2 = pack2(bw)
            total += len(d2)
            table(name + "_bw_pal", "uint16_t", ["0x0000", "0xFFFF"], 12)
            table(name + "_bw_px", "uint8_t", ["0x%02X" % v for v in d2], 24)
            c.append("static const GfxSheet %s_bw = { %d, %d, %d, 2, 2, %s_bw_pal, %s_bw_px, NULL };" % (name, w, hh, len(bw), name, name))
            twin = "BW_TWIN(&%s_bw)" % name
        c.append("const GfxSheet %s = { %d, %d, %d, %d, 4, %s_pal, %s_px, %s };" % (name, w, hh, len(frames), len(palette), name, name, twin))
        c.append("")
    h += ["", "#endif", ""]
    os.makedirs(OUT_DIR, exist_ok=True)
    open(os.path.join(OUT_DIR, "Sprites.h"), "w", newline="\n").write("\n".join(h))
    open(os.path.join(OUT_DIR, "Sprites.c"), "w", newline="\n").write("\n".join(c))
    print("%d bytes of pictures" % total)
    if "--preview" in sys.argv:
        out = sys.argv[sys.argv.index("--preview") + 1]
        cols = 8
        pv = Image.new("RGBA", (cols * 18 * 3 + 140 * 3, 2 * 18 * 3 + 6), (128, 0, 128, 255))
        x = 0
        for name, frames, bw in sheets[:2]:
            for i, f in enumerate(frames):
                pv.alpha_composite(f.resize((48, 48), Image.NEAREST), (x, 0))
                if bw:
                    pv.alpha_composite(bw[i].resize((48, 48), Image.NEAREST), (x, 54))
                x += 54
        wood = Image.new("RGBA", (128, 64))
        for wy in range(0, 64, 32):
            for wx in range(0, 128, 32):
                wood.alpha_composite(sheets[2][1][0], (wx, wy))
        pv.alpha_composite(wood.resize((384, 192), Image.NEAREST).crop((0, 0, 384, 102)), (x + 6, 0))
        pv.save(out)


if __name__ == "__main__":
    main()
