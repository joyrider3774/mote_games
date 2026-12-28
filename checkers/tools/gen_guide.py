#!/usr/bin/env python3
"""Writes docs/checkers-guide.html: Checkers's player's guide, the page Mote's gallery links to.

    python tools/gen_guide.py

Run it from anywhere. The guide goes into the docs/ folder at the root of the repository this game
is in: the parent of the game's folder in the mote_games repository, or two folders up when the game
sits in the Mote repository's games/ folder. That is where the gallery serves guides from.

The page is self-contained, like the Mote repository's own generated guides: the icon and the
screenshots (docs/img/gallery/checkers-icon.png, checkers-1.png, checkers-2.png) are embedded in it as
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
#the game's folder is <repo>/checkers here, and <repo>/games/checkers in the Mote repository
ROOT = os.path.dirname(GAME)
if os.path.basename(ROOT) == "games":
    ROOT = os.path.dirname(ROOT)
GALLERY = os.path.join(ROOT, "docs", "img", "gallery")
OUT = os.path.join(ROOT, "docs", "checkers-guide.html")
E = html.escape


def image(which):
    """docs/img/gallery/checkers-<which>.png as a data URI"""
    with open(os.path.join(GALLERY, "checkers-%s.png" % which), "rb") as f:
        return "data:image/png;base64," + base64.b64encode(f.read()).decode()

# ---- the guide's text, from the game's README.md ----------------------------------------
G = dict(
    id="checkers",
    name="Checkers",
    sub="The classic board game against the computer.",
    #background, panel, panel 2, text, dimmed text, accent, light accent, second accent, lines, grid
    pal=("#140c06", "#24150a", "#331d0e", "#fff4e0", "#c8b48c", "#ffc83c", "#fff0a0", "#6ec878", "#4a3420", "#1a1008"),
    badges=["8 RULE VARIANTS", "GIVEAWAY", "4 DIFFICULTIES", "SCORES SAVED"],
    about="""<p class="lede">Checkers is the well known board game against the computer, with four
  difficulties, a jump heuristic, eight variants of the rules and giveaway. This is the 128x128 version of
  the Playdate version, with the board taking the whole screen.</p>""",
    play="""<p>After Play you pick the variant of the rules with left / right and turn giveaway on or off
  with up / down, with the variant's rules shown; A plays it. You are white, at the bottom of the board, and
  move first. Move the cursor with the d-pad and pick one of your pieces with A: the squares it can go to are
  marked, and A on one of them moves it there. Then the computer thinks and makes its move, which stays marked
  on the board. B opens the game menu, and A + B shows the rules.</p>""",
    keys=[
        ("✚", "Move the cursor, pick in the menus; after Play ◀ ▶ pick the variant, ▲ ▼ giveaway"),
        ("A", "Pick a piece, then move it to a marked square"),
        ("B", "Drop the piece, or the game menu; back"),
        ("A + B", "The rules, straight from a game"),
    ],
    extra=[
        ("The rules", """<ul>
  <li>You <b>must take</b> a piece whenever you can, and take again with the same piece while it can</li>
  <li>Men move one square diagonally forward; a man reaching the far row is crowned a <b>king</b></li>
  <li>Take all the other side's pieces, or leave it <b>no move</b>, to win; one piece each that can not take is a <b>draw</b>,
  and so is a long while without a take or a man moved</li>
</ul>
<p>The variants differ in whether men take backwards, whether kings <b>fly</b> (move and take any distance
  along a diagonal), which take has to be made, and what happens to a man reaching the far row while taking:</p>
<ul>
  <li><b>English draughts / American checkers</b>: only kings take backwards, kings move one square, any take; a man crowned while taking stops</li>
  <li><b>Russian</b>: men take backwards, kings fly, any take; a man crowned while taking goes on as a king</li>
  <li><b>Brazilian</b> (international rules on 8x8): men take backwards, kings fly, the take with the most pieces is compulsory; a man is only crowned if his move ends on the far row</li>
  <li><b>Pool checkers</b>: men take backwards, kings fly, any take; a man is only crowned if his move ends on the far row</li>
  <li><b>Spanish</b>: kings fly, the take with the most pieces, then the most kings is compulsory</li>
  <li><b>Czech</b>: kings fly, and when a king can take, a king has to</li>
  <li><b>Thai</b>: 8 men each on 2 rows, a king taking lands right behind the piece, and taken pieces go at once</li>
  <li><b>German</b> (Dame): kings fly, but a king taking lands right behind the piece</li>
</ul>
<p>A flying king that can take again from some of the squares behind a piece has to land on one of them.
  The rules pages in the game have every variant in full.</p>"""),
        ("Giveaway", """<ul>
  <li>Giveaway (poddavki, antidraughts) can be turned on for any variant, after Play or in Options</li>
  <li>The same moves, but whoever loses all their pieces, or has <b>no move</b> left, <b>wins</b></li>
  <li>Taking stays compulsory, so the trick is making the other side take; the computer plays to lose its pieces</li>
</ul>"""),
        ("Options", """<ul>
  <li><b>CPU</b>: the difficulty, <b>Very Easy</b> to <b>Very Hard</b>: the computer looks 1 to 4 turns ahead after its own,
  deepening a turn at a time within its time limit, and past that follows the takes there are to make</li>
  <li><b>Jump Heur.</b> (the jump heuristic, on at first): how the computer weighs a position. It always counts the pieces and
  kings each side has, how far the men got and where the kings stand; with the jump heuristic on it also counts every
  piece of each side that can take (3 points each) or, when none can, every piece that can move (1 point each). So it
  steers towards positions where it has takes and moves to make and you have few; off, it goes by the pieces alone and
  plays a plainer game</li>
  <li><b>Sound</b> on or off, and the <b>Skin</b>: the colour pictures or black &amp; white ones</li>
  <li><b>Rules</b> and <b>Giveaway</b>: the same as picked after Play, remembered</li>
  <li><b>Reset Scores</b>: the games won, lost and drawn at every difficulty are saved, this clears them</li>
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
