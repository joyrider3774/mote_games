"""Makes the game's pictures (src/Sprites.h and src/Sprites.c) out of the original RetroTime's
pictures, made small enough for a 128x128 screen. A copy of retrotime_embedded's
tools/make_sprites.py that writes this port's C file.

    python tools/make_sprites.py [assets folder] [--preview out.png]

The pictures are the original RetroTime's (github.com/joyrider3774/RetroTime), the ones this game
uses copied into assets/.original in this game's folder, which is where they are read from by default; another
folder laid out the same, such as RetroTime's own assets folder, can be given instead. Every sheet below names the picture it comes from, which frames of it are
taken and the size they become:

- the frames are cut out of the sheet (a grid of cols x rows), and the part of them that is not
  transparent is found over all of them together, so an animation stays in place from frame to
  frame
- that part is made the size asked for, every pixel of the result being the average of the pixels
  it covers (Pillow's box filter, over premultiplied alpha so the edges do not darken)
- a pixel is transparent when it ends up less than half covered
- the colours of all frames of a sheet are brought down to at most 15, and the pixels written as
  4 bit indexes into them, 0 being transparent

A few pictures are drawn here rather than taken from the original, where the original has nothing
that works this small: the star field, the ladder and the road. --preview writes all of them, 4 times
as big, to look at.
"""
import os
import sys
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
OUT_DIR = os.path.join(ROOT, "src")


def rgb565(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def frames_of(path, cols, rows, indices):
    im = Image.open(path).convert("RGBA")
    tw, th = im.width // cols, im.height // rows
    out = []
    for i in indices:
        c, r = i % cols, i // cols
        out.append(im.crop((c * tw, r * th, c * tw + tw, r * th + th)))
    return out


def shrink(frames, size, pad=None):
    """the frames cut down to what is not transparent in any of them, then made size big"""
    box = None
    for f in frames:
        bb = f.getbbox()
        if bb:
            box = bb if box is None else (min(box[0], bb[0]), min(box[1], bb[1]), max(box[2], bb[2]), max(box[3], bb[3]))
    out = []
    for f in frames:
        f = f.crop(box) if box else f
        f = f.convert("RGBa").resize(size, Image.BOX).convert("RGBA")
        if pad:
            canvas = Image.new("RGBA", pad, (0, 0, 0, 0))
            canvas.alpha_composite(f, ((pad[0] - size[0]) // 2, (pad[1] - size[1]) // 2))
            f = canvas
        out.append(f)
    return out


def quantize(frames, colors=15):
    """at most colors colours over all frames: the palette (RGB tuples) and per frame the indexes,
    0 being transparent"""
    w, h = frames[0].size
    strip = Image.new("RGBA", (w, h * len(frames)))
    for i, f in enumerate(frames):
        strip.paste(f, (0, i * h))
    opaque = [px[:3] for px in strip.get_flattened_data() if px[3] >= 128]
    if not opaque:
        opaque = [(0, 0, 0)]
    unique = list(dict.fromkeys(opaque))
    if len(unique) <= colors:
        palette = unique
    else:
        sample = Image.new("RGB", (len(opaque), 1))
        sample.putdata(opaque)
        q = sample.quantize(colors=colors, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
        pal = q.getpalette()[:colors * 3]
        palette = [tuple(pal[i * 3:i * 3 + 3]) for i in range(colors)]
        palette = list(dict.fromkeys(palette))

    def nearest(c):
        return min(range(len(palette)), key=lambda i: sum((a - b) ** 2 for a, b in zip(palette[i], c)))

    cache = {}
    indexed = []
    for f in frames:
        idx = []
        for px in f.get_flattened_data():
            if px[3] < 128:
                idx.append(0)
            else:
                c = px[:3]
                if c not in cache:
                    cache[c] = nearest(c) + 1
                idx.append(cache[c])
        indexed.append(idx)
    return palette, indexed


def tint(frames, color):
    out = []
    for f in frames:
        px = [(r * color[0] // 255, g * color[1] // 255, b * color[2] // 255, a) for r, g, b, a in f.get_flattened_data()]
        t = Image.new("RGBA", f.size)
        t.putdata(px)
        out.append(t)
    return out


# ---------------------------------------------------------------------------
# pictures drawn here
# ---------------------------------------------------------------------------

def drawn(w, h, painter, frames=1):
    out = []
    for i in range(frames):
        im = Image.new("RGBA", (w, h), (0, 0, 0, 0))
        painter(ImageDraw.Draw(im), i)
        out.append(im)
    return out


def stars(d, i):
    # a 32x32 tile of stars, the same every time
    import random
    rnd = random.Random(3774)
    for _ in range(7):
        x, y = rnd.randrange(32), rnd.randrange(16)
        c = rnd.choice([(255, 255, 255), (170, 170, 210), (110, 110, 160), (255, 220, 150)])
        d.point((x, y), fill=c + (255,))


def ladder(d, i):
    # 8 wide, one rung every 4 pixels
    brown, light = (150, 90, 40, 255), (210, 150, 80, 255)
    d.line([(1, 0), (1, 3)], fill=light)
    d.line([(6, 0), (6, 3)], fill=brown)
    d.line([(1, 1), (6, 1)], fill=light)


def road(d, i):
    # a lane of road 8 high: asphalt with a dashed line along the top
    d.rectangle([0, 0, 15, 7], fill=(60, 60, 68, 255))
    d.line([(0, 0), (7, 0)], fill=(220, 220, 220, 255))
    d.point((3, 4), fill=(72, 72, 80, 255))
    d.point((12, 6), fill=(52, 52, 58, 255))


def harpoon(d, i):
    # the tip of Bubble Buster's harpoon, the line under it is drawn by the game
    d.polygon([(2, 0), (0, 3), (4, 3)], fill=(230, 230, 240, 255))
    d.line([(2, 3), (2, 5)], fill=(180, 180, 190, 255))


def grass_toady(d, i):
    # Toady's grass rows: green with a few tufts, no lines that line up from tile to tile
    d.rectangle([0, 0, 7, 7], fill=(56, 150, 56, 255))
    for x, y in [(1, 1), (5, 2), (2, 5), (6, 6), (4, 4)]:
        d.point((x, y), fill=(90, 190, 80, 255))
    for x, y in [(3, 0), (0, 4), (7, 3), (5, 7)]:
        d.point((x, y), fill=(40, 120, 44, 255))


def grass_pang(d, i):
    # Bubble Buster's ground
    d.rectangle([0, 0, 7, 7], fill=(92, 60, 30, 255))
    d.rectangle([0, 0, 7, 2], fill=(60, 170, 60, 255))
    d.point((2, 3), fill=(60, 170, 60, 255))
    d.point((6, 3), fill=(40, 130, 40, 255))
    d.point((4, 5), fill=(120, 80, 40, 255))


def floor_dave(d, i):
    # Faster Dave's floors, 8x4 stone
    d.rectangle([0, 0, 7, 3], fill=(120, 110, 130, 255))
    d.line([(0, 0), (7, 0)], fill=(180, 170, 190, 255))
    d.line([(0, 3), (7, 3)], fill=(70, 60, 80, 255))
    d.point((3, 1), fill=(70, 60, 80, 255))
    d.point((3, 2), fill=(70, 60, 80, 255))


# ---------------------------------------------------------------------------
# the sheets
# ---------------------------------------------------------------------------

def sheets(assets):
    A = lambda p: os.path.join(assets, p)
    s = []

    def take(name, path, cols, rows, idx, size, pad=None):
        s.append((name, shrink(frames_of(A(path), cols, rows, idx), size, pad)))

    # Invaders: the three kinds of enemy, the player and an explosion
    take("sprInvader1", "spaceinvaders/enemy1.png", 5, 1, [0, 2], (9, 7))
    take("sprInvader2", "spaceinvaders/enemy2.png", 4, 1, [0, 2], (9, 7))
    take("sprInvader3", "spaceinvaders/enemy3.png", 4, 1, [0, 2], (9, 7))
    take("sprInvPlayer", "spaceinvaders/player.png", 5, 1, [0], (11, 8))
    take("sprExplosion", "spaceinvaders/explosion.png", 7, 1, [2, 4, 5], (8, 8))
    # the asteroids shielding the player, smaller the more they are hit
    rock = frames_of(A("spaceinvaders/asteroid-01.png"), 1, 1, [0])
    s.append(("sprAsteroid", shrink(rock, (12, 12)) + shrink(rock, (8, 8), (12, 12))))

    # Brick Breaker
    take("sprPaddle", "breakout/paddle.png", 1, 1, [0], (16, 4))
    take("sprBall", "breakout/ball.png", 1, 1, [0], (3, 3))

    # Toady: the pet (down, left, right, up), the cars, the plants on the water and the fruit
    # down, left and up: right is left mirrored by the game
    take("sprToady", "frog/player.png", 12, 8, [4, 16, 40], (8, 8))
    # every car picture holds the car driving right and driving left, only right is kept and the
    # game mirrors it for left
    take("sprCar1", "frog/taxi.png", 2, 1, [0], (10, 7))
    take("sprCar2", "frog/police.png", 2, 1, [0], (10, 7))
    take("sprCar3", "frog/ambulance.png", 2, 1, [0], (9, 7))
    take("sprCar4", "frog/carblue.png", 2, 1, [0], (10, 7))
    take("sprCar5", "frog/garbagetruck.png", 2, 1, [0], (9, 7))
    take("sprPlant", "frog/waterplant.png", 2, 1, [1], (8, 8))
    take("sprFruit", "frog/cherry.png", 1, 1, [0], (6, 6))
    s[-1] = ("sprFruit", s[-1][1] + shrink(frames_of(A("frog/apple.png"), 1, 1, [0]), (6, 6))
             + shrink(frames_of(A("frog/lemon.png"), 1, 1, [0]), (6, 6)))
    # the two water frames from the original, the grass drawn here: the original's grass tile
    # shrinks to stripes
    water = frames_of(A("frog/watergrass.png"), 5, 3, [5, 7])
    s.append(("sprWater", [f.convert("RGBa").resize((8, 8), Image.BOX).convert("RGBA") for f in water] + drawn(8, 8, grass_toady)))
    s.append(("sprRoad", drawn(16, 8, road)))

    # Bubble Buster: the bubbles in their three sizes, the player and the harpoon's tip
    ball = frames_of(A("pang/ball.png"), 1, 1, [0])
    # the original tints its white bubble, here the sizes get colours of their own
    s.append(("sprBubble3", tint(shrink(ball, (16, 16)), (255, 80, 80))))
    s.append(("sprBubble2", tint(shrink(ball, (10, 10)), (255, 170, 60))))
    s.append(("sprBubble1", tint(shrink(ball, (6, 6)), (110, 255, 70))))
    # standing with the back turned, then walking right: the game mirrors it for left
    take("sprPangPlayer", "pang/character.png", 12, 8, [37, 24, 25, 26], (9, 12))
    s.append(("sprHarpoon", drawn(5, 6, harpoon)))
    s.append(("sprGround", drawn(8, 8, grass_pang)))

    # Faster Dave: Dave standing, running, jumping and climbing, the enemy (small and the big one on
    # the top floor), the key, the balls to collect, the ladder and the floor
    # standing, running (2), jumping, climbing (the game mirrors it every few pixels)
    idle = frames_of(A("faster dave/Character_character_idle.png"), 1, 15, [0])
    run = frames_of(A("faster dave/Character_character_run.png"), 1, 7, [1, 4])
    jump = frames_of(A("faster dave/Character_character_jump_up.png"), 1, 6, [3])
    climb = frames_of(A("faster dave/Character_character_climb.png"), 1, 15, [0])
    s.append(("sprDave", shrink(idle + run + jump + climb, (10, 14))))
    take("sprEnemy", "faster dave/enemy.png", 3, 4, [3, 4, 5], (8, 8))
    take("sprKey", "faster dave/key.png", 1, 1, [0], (8, 4))
    orbs = []
    for c in ["red", "blue", "green", "purple", "brown"]:
        orbs += shrink(frames_of(A("faster dave/orb%s.png" % c), 1, 1, [0]), (6, 6))
    s.append(("sprOrb", orbs))
    s.append(("sprLadder", drawn(8, 4, ladder)))
    s.append(("sprFloor", drawn(8, 4, floor_dave)))

    return s


# the black & white skin's own versions of the pictures drawn here, white on black so the sprites
# (white with black outlines) stand out on them
W, K = (255, 255, 255, 255), (0, 0, 0, 255)


def bw_water(d, i):
    # little waves, moving a pixel to the side from one frame to the next; the grass has dots
    d.rectangle([0, 0, 7, 7], fill=K)
    o = i
    for x, y in [(0, 2), (1, 1), (2, 1), (3, 2), (4, 6), (5, 5), (6, 5), (7, 6)]:
        d.point(((x + o) % 8, y), fill=W)


def bw_grass(d, i):
    d.rectangle([0, 0, 7, 7], fill=K)
    for x, y in [(1, 1), (5, 2), (3, 5), (7, 6)]:
        d.point((x, y), fill=W)


def bw_road(d, i):
    d.rectangle([0, 0, 15, 7], fill=K)
    d.line([(0, 0), (7, 0)], fill=W)


def bw_ground(d, i):
    d.rectangle([0, 0, 7, 7], fill=K)
    d.line([(0, 0), (7, 0)], fill=W)
    d.point((2, 2), fill=W)
    d.point((6, 4), fill=W)


def bw_floor(d, i):
    d.rectangle([0, 0, 7, 3], fill=W)
    d.line([(0, 3), (7, 3)], fill=K)
    d.point((3, 1), fill=K)
    d.point((3, 2), fill=K)


def bw_ladder(d, i):
    d.line([(1, 0), (1, 3)], fill=W)
    d.line([(6, 0), (6, 3)], fill=W)
    d.line([(1, 1), (6, 1)], fill=W)


def bw_harpoon(d, i):
    d.polygon([(2, 0), (0, 3), (4, 3)], fill=W)
    d.line([(2, 3), (2, 5)], fill=W)


# Toady's cars in black & white, drawn here pixel by pixel: the Playdate's car pictures are 78
# pixels wide and keep nothing of their windows and wheels at 10. Facing right, as the colour
# ones: W white, K black, . see-through
BW_CARS = {
    "sprCar1": ["....WW....",     # the taxi, its sign on the roof and a checkered stripe
                "..WWWWWW..",
                ".WKKWKKWW.",
                "WWWWWWWWWW",
                "WKWKWKWKWW",
                ".WKW..WKW.",
                "..W....W.."],
    "sprCar2": ["....KW....",     # the police car, its light and a stripe
                "..WWWWWW..",
                ".WKKWKKWW.",
                "WWWWWWWWWW",
                "WWKKKKKKWW",
                ".WKW..WKW.",
                "..W....W.."],
    "sprCar3": ["WWWWWW...",      # the ambulance, a cross on its side
                "WWKWWWW..",
                "WKKKWWKW.",
                "WWKWWWWWW",
                "WWWWWWWWW",
                ".WKW.WKW.",
                "..W...W.."],
    "sprCar4": ["..........",     # the blue car, a plain one
                "...WWWW...",
                "..WKKWKKW.",
                "WWWWWWWWWW",
                "WWWWWWWWWW",
                ".WKW..WKW.",
                "..W....W.."],
    "sprCar5": ["WWWWW....",      # the garbage truck, its container behind the cab
                "WKWKW.WW.",
                "WKWKW.WKW",
                "WKWKWWWWW",
                "WWWWWWWWW",
                ".WKW.WKW.",
                "..W...W.."],
}


def from_art(rows):
    im = Image.new("RGBA", (len(rows[0]), len(rows)), (0, 0, 0, 0))
    im.putdata([W if c == "W" else (K if c == "K" else (0, 0, 0, 0)) for row in rows for c in row])
    return [im]


def bw_outline(frames):
    """A black & white picture made from a colour one that is already small: the pixels on its edge
    black, the dark ones inside black, the rest white, the Playdate pictures' own style. For the few
    sheets whose Playdate picture does not survive being made this small"""
    lum = lambda r, g, b: (r * 299 + g * 587 + b * 114) // 1000
    out = []
    for f in frames:
        w, h = f.size
        px = list(f.get_flattened_data())
        op = [p[3] >= 128 for p in px]
        ls = [lum(*p[:3]) for p, o in zip(px, op) if o]
        cut = (sum(ls) / len(ls)) * 0.6 if ls else 60
        im = Image.new("RGBA", (w, h), (0, 0, 0, 0))
        res = []
        for y in range(h):
            for x in range(w):
                i = y * w + x
                if not op[i]:
                    res.append((0, 0, 0, 0))
                    continue
                edge = any(not (0 <= x + dx < w and 0 <= y + dy < h) or not op[(y + dy) * w + x + dx]
                           for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))
                res.append((0, 0, 0, 255) if edge or lum(*px[i][:3]) < cut else (255, 255, 255, 255))
        im.putdata(res)
        out.append(im)
    return out


def bw_sheets(assets, sizes, colour):
    """The black & white skin's twins of the sheets above, from the Playdate version's own black and
    white pictures (github.com/joyrider3774/retrotime_playdate, copied into assets/playdate): the same
    frames, made the same size as the colour sheet they stand in for. sizes says how big that is. A
    sheet that has none here (the water, the road, the ground, the ladder, the floor and the harpoon's
    tip) has a black & white version drawn by this script"""
    A = lambda p: os.path.join(assets, "playdate", p)
    out = {}

    def take(name, path, cols, rows, idx, pad=None):
        size = sizes[name] if pad is None else pad[0]
        out[name] = shrink(frames_of(A(path), cols, rows, idx), size, pad[1] if pad else None)

    take("sprInvader1", "invaders/enemy1.png", 5, 1, [0, 2])
    take("sprInvader2", "invaders/enemy2.png", 4, 1, [0, 2])
    take("sprInvader3", "invaders/enemy3.png", 4, 1, [0, 2])
    take("sprInvPlayer", "invaders/player.png", 5, 1, [0])
    take("sprExplosion", "invaders/explosion.png", 7, 1, [2, 4, 5])
    rock = frames_of(A("invaders/asteroid-01.png"), 1, 1, [0])
    out["sprAsteroid"] = shrink(rock, (12, 12)) + shrink(rock, (8, 8), (12, 12))
    # the paddle, the ball, the fruit and Faster Dave's enemy come out better outlined from their
    # colour pictures than made this small from the Playdate's
    for name in ("sprPaddle", "sprBall", "sprFruit", "sprEnemy"):
        out[name] = bw_outline(colour[name])
    # the Playdate's sheet holds one pet only, 3 by 4: down, left and up are 1, 4 and 10
    take("sprToady", "frog/player.png", 3, 4, [1, 4, 10])
    for name, rows in BW_CARS.items():
        out[name] = from_art(rows)
    take("sprPlant", "frog/waterplant.png", 2, 1, [1])
    ball = frames_of(A("pang/ball.png"), 1, 1, [0])
    for name in ("sprBubble3", "sprBubble2", "sprBubble1"):
        out[name] = shrink(ball, sizes[name])
    take("sprPangPlayer", "pang/character.png", 12, 8, [37, 24, 25, 26])
    idle = frames_of(A("fasterdave/Character_character_idle.png"), 1, 15, [0])
    run = frames_of(A("fasterdave/Character_character_run.png"), 1, 7, [1, 4])
    jump = frames_of(A("fasterdave/Character_character_jump_up.png"), 1, 6, [3])
    climb = frames_of(A("fasterdave/Character_character_climb.png"), 1, 15, [0])
    out["sprDave"] = shrink(idle + run + jump + climb, sizes["sprDave"])
    take("sprKey", "fasterdave/key.png", 1, 1, [0])
    take("sprOrb", "fasterdave/orbs.png", 5, 1, [0, 1, 2, 3, 4])
    # the pictures drawn here have black & white versions drawn here as well
    out["sprWater"] = drawn(8, 8, bw_water, 2) + drawn(8, 8, bw_grass)
    out["sprRoad"] = drawn(16, 8, bw_road)
    out["sprGround"] = drawn(8, 8, bw_ground)
    out["sprFloor"] = drawn(8, 4, bw_floor)
    out["sprLadder"] = drawn(8, 4, bw_ladder)
    out["sprHarpoon"] = drawn(5, 6, bw_harpoon)
    return out


def bw_pixels(frames):
    """2 bits a pixel, four pixels a byte, the leftmost in the top two bits: 0 transparent, 1 black,
    2 white. The pictures are black and white already, made smaller they have greys, which go to
    black or white by the sheet's own average"""
    w, h = frames[0].size
    row = (w + 3) // 4
    data, idxs = [], []
    lum = lambda r, g, b: (r * 299 + g * 587 + b * 114) // 1000
    # the line between black and white: the average of the sheet's own pixels, so a picture keeps
    # as much of both as it can at this size rather than going all one or the other
    opaque = [lum(r, g, b) for f in frames for r, g, b, a in f.get_flattened_data() if a >= 96]
    cut = sum(opaque) / len(opaque) if opaque else 128
    for f in frames:
        px = list(f.get_flattened_data())
        idx = [0 if a < 96 else (2 if lum(r, g, b) >= cut else 1) for r, g, b, a in px]
        idxs.append(idx)
        for y in range(h):
            for x in range(0, row * 4, 4):
                v = 0
                for k in range(4):
                    v = (v << 2) | (idx[y * w + x + k] if x + k < w else 0)
                data.append(v)
    return data, idxs


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    assets = args[0] if args else os.path.join(ROOT, "assets", ".original")
    preview = None
    if "--preview" in sys.argv:
        preview = sys.argv[sys.argv.index("--preview") + 1]
        if preview in args:
            args.remove(preview)
            assets = args[0] if args else os.path.join(ROOT, "assets", ".original")

    h = ["#ifndef SPRITES_H", "#define SPRITES_H", "",
         "//Made by tools/make_sprites.py out of the original RetroTime's pictures, do not edit", "",
         '#include "Gfx.h"', ""]
    c = ['#include <stdint.h>', '#include <stddef.h>', '#include "Platform.h"', '#include "Sprites.h"', "",
         "//Made by tools/make_sprites.py out of the original RetroTime's pictures, do not edit", "",
         "//a sheet's black & white picture, only when that skin is in the build (BLACKWHITE_SKIN in Defines.h)",
         "#if BLACKWHITE_SKIN", "#define BW_TWIN(sheet) (sheet)", "#else", "#define BW_TWIN(sheet) NULL", "#endif", ""]
    total = 0
    shown = []
    colour = sheets(assets)
    bw = bw_sheets(assets, {name: frames[0].size for name, frames in colour}, dict(colour))
    for name, frames in colour:
        w, hh = frames[0].size
        palette, indexed = quantize(frames)
        row = (w + 1) // 2
        data = []
        for idx in indexed:
            for y in range(hh):
                for x in range(0, row * 2, 2):
                    a = idx[y * w + x] if x < w else 0
                    b = idx[y * w + x + 1] if x + 1 < w else 0
                    data.append((a << 4) | b)
        # only the colours the sheet uses; index 0 (transparent) has no entry, so pixel p is
        # palette[p - 1]
        pal = [rgb565(*p) for p in palette]
        c.append("static const uint16_t %s_pal[%d] PLATFORM_PROGMEM = { %s };" % (name, len(pal), ", ".join("0x%04X" % v for v in pal)))
        c.append("static const uint8_t %s_px[%d] PLATFORM_PROGMEM = {" % (name, len(data)))
        for i in range(0, len(data), 16):
            c.append("\t" + ", ".join("0x%02X" % v for v in data[i:i + 16]) + ",")
        c.append("};")
        twin = "NULL"
        if name in bw:
            assert bw[name][0].size == (w, hh) and len(bw[name]) == len(frames), name
            bdata, bidx = bw_pixels(bw[name])
            c.append("#if BLACKWHITE_SKIN")
            c.append("static const uint16_t %s_bw_pal[2] PLATFORM_PROGMEM = { 0x0000, 0xFFFF };" % name)
            c.append("static const uint8_t %s_bw_px[%d] PLATFORM_PROGMEM = {" % (name, len(bdata)))
            for i in range(0, len(bdata), 16):
                c.append("\t" + ", ".join("0x%02X" % v for v in bdata[i:i + 16]) + ",")
            c.append("};")
            c.append("static const GfxSheet %s_bw = { %d, %d, %d, 2, 2, %s_bw_pal, %s_bw_px, NULL };" % (name, w, hh, len(frames), name, name))
            c.append("#endif")
            twin = "BW_TWIN(&%s_bw)" % name
            total += len(bdata) + 4
            for idx in bidx:
                im = Image.new("RGBA", (w, hh), (0, 0, 0, 0))
                im.putdata([(255, 0, 255, 255) if i == 0 else ((0, 0, 0, 255) if i == 1 else (255, 255, 255, 255)) for i in idx])
                shown.append(im)
            shown.append(None)
        c.append("const GfxSheet %s = { %d, %d, %d, %d, 4, %s_pal, %s_px, %s };" % (name, w, hh, len(frames), len(pal), name, name, twin))
        c.append("")
        h.append("extern const GfxSheet %s; //%dx%d, %d frame%s" % (name, w, hh, len(frames), "" if len(frames) == 1 else "s"))
        total += len(data) + 2 * len(pal)
        # what it will look like, from the indexes and the palette
        for idx in indexed:
            im = Image.new("RGBA", (w, hh), (0, 0, 0, 0))
            im.putdata([(0, 0, 0, 0) if i == 0 else tuple(palette[i - 1]) + (255,) for i in idx])
            shown.append(im)
        shown.append(None)
    h += ["", "#endif", ""]
    open(os.path.join(OUT_DIR, "Sprites.h"), "w", newline="\n").write("\n".join(h))
    open(os.path.join(OUT_DIR, "Sprites.c"), "w", newline="\n").write("\n".join(c))
    print("%d bytes of pictures" % total)

    if preview:
        z = 4
        out = Image.new("RGBA", (600, 2200), (36, 36, 60, 255))
        x = y = 4
        rowh = 0
        for im in shown:
            if im is None:
                x = 4
                y += rowh + 6
                rowh = 0
                continue
            big = im.resize((im.width * z, im.height * z), Image.NEAREST)
            if x + big.width > 596:
                x = 4
                y += rowh + 4
                rowh = 0
            out.alpha_composite(big, (x, y))
            x += big.width + 4
            rowh = max(rowh, big.height)
        out = out.crop((0, 0, 600, min(2200, y + 4)))
        out.save(preview)


if __name__ == "__main__":
    main()
