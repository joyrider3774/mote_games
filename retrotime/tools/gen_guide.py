#!/usr/bin/env python3
"""Writes docs/retrotime-guide.html: RetroTime's player's guide, the page Mote's gallery links to.

    python tools/gen_guide.py

Run it from anywhere. The guide goes into the docs/ folder at the root of the repository this game
is in: the parent of the game's folder in the mote_games repository, or two folders up when the game
sits in the Mote repository's games/ folder. That is where the gallery serves guides from.

The page is self-contained, like the Mote repository's own generated guides: the icon and the
screenshots (docs/img/gallery/retrotime-icon.png, retrotime-1.png, retrotime-2.png) are embedded in it as
base64, so the HTML file is all there is to publish.

The guide's text is in G below, written from the game's README.md; the Credits section is read
from README.md every time this runs, so it follows the README. Edit G or the README, then run this
again.
"""
import base64
import html
import os
import re

GAME = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
#the game's folder is <repo>/retrotime here, and <repo>/games/retrotime in the Mote repository
ROOT = os.path.dirname(GAME)
if os.path.basename(ROOT) == "games":
    ROOT = os.path.dirname(ROOT)
GALLERY = os.path.join(ROOT, "docs", "img", "gallery")
OUT = os.path.join(ROOT, "docs", "retrotime-guide.html")
E = html.escape


def image(which):
    """docs/img/gallery/retrotime-<which>.png as a data URI"""
    with open(os.path.join(GALLERY, "retrotime-%s.png" % which), "rb") as f:
        return "data:image/png;base64," + base64.b64encode(f.read()).decode()

# ---- the guide's text, from the game's README.md ----------------------------------------
G = dict(
    id="retrotime",
    name="RetroTime",
    sub="8 retro based games, 3 game modes.",
    #background, panel, panel 2, text, dimmed text, accent, light accent, second accent, lines, grid
    pal=("#06081a", "#0c1030", "#131840", "#eef0ff", "#9aa0c8", "#ffd400", "#fff0a0", "#28acff", "#26305c", "#10142e"),
    badges=["8 GAMES", "3 GAME MODES", "HIGH SCORES"],
    about="""<p class="lede">RetroTime is a collection of 8 retro based games, each playable in 3 game
  modes: Invaders, Brick Breaker, Toady, Snakey, Bubble Buster, Block Stacker, Color Invasion and
  Faster Dave. Every game is laid out again for the 128x128 screen, with the original's pictures made
  small for it.</p>""",
    play="""<p>Pick Start, then a game mode and, except in the Retro Carousel, a game. The d-pad moves,
  A shoots, jumps, rotates or speeds up depending on the game, and B pauses: the pause menu has every
  game's help. In Block Stacker Up drops the piece.</p>""",
    keys=[
        ("✚", "Move, pick in the menus"),
        ("A", "Shoot, jump, rotate or speed up, depending on the game; confirm"),
        ("B", "Pause menu in a game, back in the menus"),
        ("▲", "Drop a piece in Block Stacker"),
    ],
    extra=[
        ("Game modes", """<ul>
  <li><b>Retro Carousel</b>: all 8 games for 2 minutes each, one after the other, for the highest total; dying takes points off</li>
  <li><b>Lives Mode</b>: one game with a few lives, over when there are none left</li>
  <li><b>Time Attack</b>: one game for 5 minutes; dying takes points off</li>
</ul>"""),
        ("The games", """<ul>
  <li><b>Invaders</b> (Space Invaders): shoot the enemies before they reach your asteroids</li>
  <li><b>Brick Breaker</b> (Breakout): bounce the ball into the blocks, hold A to move faster</li>
  <li><b>Toady</b> (Frogger): keep moving up, ride the plants over the water, collect fruit</li>
  <li><b>Snakey</b> (Snake): eat to grow, a longer snake scores more</li>
  <li><b>Bubble Buster</b> (Pang): shoot the bubbles, they split into smaller ones</li>
  <li><b>Block Stacker</b> (Tetris): make full rows; A rotates, Up drops</li>
  <li><b>Color Invasion</b> (Ram-It): shoot the coloured bars back before they reach the rail</li>
  <li><b>Faster Dave</b> (Fast Eddie): collect the balls, jump over enemies, 9 balls free the key</li>
</ul>"""),
    ],
)

# ---- the page ----------------------------------------------------------------------------

def md_inline(t):
    """Markdown inline -> HTML: links, bare URLs, `code`, **bold**."""
    out, last = [], 0
    pat = re.compile(r"\[([^\]]+)\]\(([^)]+)\)|`([^`]+)`|\*\*([^*]+)\*\*|(https?://[^\s)]+)")
    for m in pat.finditer(t):
        out.append(E(t[last:m.start()]))
        if m.group(1):
            out.append('<a href="%s">%s</a>' % (E(m.group(2)), E(m.group(1))))
        elif m.group(3):
            out.append("<code>%s</code>" % E(m.group(3)))
        elif m.group(4):
            out.append("<b>%s</b>" % E(m.group(4)))
        else:
            out.append('<a href="%s">%s</a>' % (E(m.group(5)), E(m.group(5))))
        last = m.end()
    out.append(E(t[last:]))
    return "".join(out)


def md_block(text):
    """The few markdown block forms the Credits sections use: ###/#### headings, lists, paragraphs."""
    out, para, items = [], [], []

    def flush():
        if para:
            out.append("<p>%s</p>" % md_inline(" ".join(para)))
            para.clear()
        if items:
            out.append("<ul>%s</ul>" % "".join("<li>%s</li>" % md_inline(i) for i in items))
            items.clear()

    for line in text.splitlines():
        s = line.strip()
        if not s:
            flush()
        elif s.startswith("#"):
            flush()
            level = len(s) - len(s.lstrip("#"))
            out.append("<h3>%s</h3>" % md_inline(s.lstrip("#").strip()) if level <= 3
                       else '<h4>%s</h4>' % md_inline(s.lstrip("#").strip()))
        elif s.startswith("- "):
            if para:
                flush()
            items.append(s[2:])
        else:
            if items:
                flush()
            para.append(s)
    flush()
    return "\n".join(out)


def credits_of(gid):
    s = open(os.path.join(GAME, "README.md"), encoding="utf-8").read()
    m = re.search(r"(?ms)^## Credits\n(.*?)(?=^#{1,2} |\Z)", s)
    return md_block(m.group(1))


def keys(rows):
    return '<div class="keys">\n' + "\n".join(
        '    <span class="kb">%s</span><span>%s</span>' % (k, v) for k, v in rows) + "\n  </div>"


COMMON_KEYS = [
    ("A + ◀ + ▼", "Show or hide the debug info (frame rate and memory)"),
    ("MENU", "Hold it for 3 seconds on its own: Mote's engine menu, with volume, brightness and <b>Return to lobby</b>"),
]

def emu(bumpers):
    return ('<div class="tip"><b>In the Mote emulator</b> the d-pad is the arrow keys, A is <code>.</code> or '
            '<code>K</code>, B is <code>,</code> or <code>J</code>' +
            (', the left bumper is Left Shift and the right bumper is Space.' if bumpers else '.') + '</div>')

CSS = """  :root{
    --bg:%s; --panel:%s; --panel2:%s; --ink:%s;
    --dim:%s; --accent:%s; --accentl:%s; --alt:%s;
    --line:%s; --grid:%s;
  }
  *{box-sizing:border-box}
  html{scroll-behavior:smooth}
  body{margin:0;background:var(--bg);color:var(--ink);
    font:16px/1.6 -apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,Helvetica,Arial,sans-serif;}
  img{max-width:100%%;image-rendering:pixelated;image-rendering:crisp-edges;}
  a{color:var(--accentl);text-decoration:none}
  a:hover{text-decoration:underline}
  .wrap{max-width:960px;margin:0 auto;padding:0 20px}

  header.hero{background:
      radial-gradient(120%% 140%% at 80%% -20%%, var(--line) 0%%, transparent 55%%),
      linear-gradient(180deg,var(--panel2),var(--bg));
    border-bottom:2px solid var(--accent);padding:38px 0 30px;}
  .hrow{display:flex;gap:22px;align-items:center;flex-wrap:wrap}
  .hicon{width:120px;height:120px;border:2px solid var(--line);border-radius:8px;
    background:var(--bg);flex:0 0 auto;box-shadow:0 6px 20px rgba(0,0,0,.5)}
  .htext h1{margin:0;font-size:2.6rem;letter-spacing:.06em;color:var(--accent);
    text-shadow:0 2px 0 rgba(0,0,0,.6);font-weight:800;text-transform:uppercase}
  .htext .sub{color:var(--ink);font-size:1.15rem;margin-top:2px}
  .htext .by{color:var(--dim);font-size:.9rem;margin-top:8px;letter-spacing:.04em}
  .badges{margin-top:14px;display:flex;gap:8px;flex-wrap:wrap}
  .badge{background:var(--panel2);border:1px solid var(--line);color:var(--accentl);
    font-size:.78rem;padding:4px 10px;border-radius:20px;letter-spacing:.04em}

  nav.toc{position:sticky;top:0;z-index:5;background:var(--bg);opacity:.97;
    border-bottom:1px solid var(--line)}
  nav.toc .wrap{display:flex;gap:4px;flex-wrap:wrap;padding:8px 20px}
  nav.toc a{color:var(--dim);font-size:.82rem;padding:5px 10px;border-radius:6px}
  nav.toc a:hover{color:var(--ink);background:var(--panel);text-decoration:none}

  section{padding:34px 0 8px;border-bottom:1px solid var(--grid)}
  h2{font-size:1.5rem;color:var(--accentl);margin:0 0 4px;letter-spacing:.03em;
    display:flex;align-items:baseline;gap:10px}
  h2::before{content:"\\25B8";color:var(--accent);font-size:1rem}
  .lede{color:var(--dim);margin:0 0 20px;max-width:70ch}
  h3{color:var(--accent);margin:22px 0 8px;font-size:1.05rem}
  h4{color:var(--accentl);margin:16px 0 4px;font-size:.95rem}
  p{max-width:74ch}
  ul{max-width:74ch}
  li{margin:4px 0}
  b,strong{color:var(--ink)}
  code{background:var(--panel2);border:1px solid var(--line);border-radius:4px;
    padding:1px 6px;font-size:.88em;color:var(--accentl)}

  .grid{display:grid;gap:14px}
  .g2{grid-template-columns:repeat(2,minmax(0,256px))}
  @media(max-width:600px){.g2{grid-template-columns:1fr}}
  .shot{border:1px solid var(--line);border-radius:8px;display:block;width:100%%}
  .shotcap{color:var(--dim);font-size:.82rem;text-align:center;margin-top:6px}

  .tw{overflow-x:auto;margin:6px 0 4px;-webkit-overflow-scrolling:touch}
  table{border-collapse:collapse;width:100%%;min-width:480px;font-size:.9rem}
  th,td{padding:8px 10px;text-align:left;border-bottom:1px solid var(--line)}
  thead th{color:var(--accentl);font-size:.76rem;text-transform:uppercase;letter-spacing:.06em;
    border-bottom:2px solid var(--line);white-space:nowrap}
  tbody tr:hover{background:var(--panel)}
  td.nm{font-weight:600;color:var(--ink);white-space:nowrap}

  .keys{display:grid;grid-template-columns:auto 1fr;gap:10px 16px;align-items:start;
    max-width:74ch}
  .kb{background:var(--panel2);border:1px solid var(--dim);border-bottom-width:3px;
    border-radius:6px;padding:3px 10px;font-weight:700;color:var(--accentl);font-size:.85rem;
    white-space:nowrap;justify-self:start;text-align:center;min-width:44px}

  .tip{background:var(--panel);border:1px solid var(--line);border-left:3px solid var(--accent);
    border-radius:8px;padding:12px 16px;margin:14px 0;max-width:74ch}
  .tip b{color:var(--accentl)}

  footer{padding:28px 0 44px;color:var(--dim);font-size:.85rem}"""


def page(g):
    gid, name = g["id"], g["name"]
    extra_secs = [(re.sub(r"\W+", "", t.lower()), t, body) for t, body in g["extra"]]
    toc = [("start", "The game"), ("play", "How to play"), ("controls", "Controls")] + \
          [(i, t) for i, t, _ in extra_secs] + [("credits", "Credits")]
    out = ["""<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>%s — Player's Guide</title>
<style>
%s
</style>
</head>
<body>
""" % (E(html.unescape(name)), CSS % g["pal"])]
    out.append("""<header class="hero">
  <div class="wrap">
    <div class="hrow">
      <img class="hicon" src="%s" alt="%s icon">
      <div class="htext">
        <h1>%s</h1>
        <div class="sub">%s</div>
        <div class="by">by joyrider3774 · for the Thumby Color</div>
        <div class="badges">
%s
        </div>
      </div>
    </div>
  </div>
</header>

<nav class="toc"><div class="wrap">
%s
</div></nav>

<main class="wrap">
""" % (image("icon"), name, name, g["sub"],
       "\n".join('          <span class="badge">%s</span>' % b for b in g["badges"]),
       "\n".join('  <a href="#%s">%s</a>' % (i, t) for i, t in toc)))
    out.append("""<section id="start">
  <h2>The game</h2>
  %s
  <div class="grid g2">
    <div><img class="shot" src="%s" alt="%s title screen"><div class="shotcap">The title screen</div></div>
    <div><img class="shot" src="%s" alt="%s in game"><div class="shotcap">In game</div></div>
  </div>
</section>

<section id="play">
  <h2>How to play</h2>
  %s
</section>

<section id="controls">
  <h2>Controls</h2>
  %s
  %s
</section>
""" % (g["about"], image("1"), name, image("2"), name, g["play"], keys(g["keys"] + COMMON_KEYS), emu(any(k in ("LB", "RB") for k, _ in g["keys"]))))
    for i, t, body in extra_secs:
        out.append("""
<section id="%s">
  <h2>%s</h2>
  %s
</section>
""" % (i, t, body))
    out.append("""
<section id="credits">
  <h2>Credits</h2>
%s
</section>

</main>
<footer><div class="wrap">%s · by joyrider3774 · a Mote engine game for the Thumby Color ·
<a href="https://github.com/joyrider3774/%s_embedded">the original %s_embedded</a></div></footer>
</body>
</html>
""" % (credits_of(gid), name, gid, gid))
    return "".join(out)


if __name__ == "__main__":
    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with open(OUT, "w", encoding="utf-8", newline="\n") as f:
        f.write(page(G))
    print("wrote", os.path.normpath(OUT))
