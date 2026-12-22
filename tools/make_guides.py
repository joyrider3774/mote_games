#!/usr/bin/env python3
"""Writes docs/<id>-guide.html for every game, the player's guides Mote's gallery links to.

    python tools/make_guides.py

The pages have the shape of the guides in Mote's own docs/ (a header with the icon, a contents
bar, sections, a footer) and use the gallery's pictures in docs/img/gallery/, with paths relative
to docs/ so the pages can go into the Mote repository's docs/ as they are. The text of each guide
is in GAMES below, taken from the games' READMEs; the Credits section is read from each game's
README.md every time, so it follows that README. Edit GAMES or a README, then run this again."""
import html
import os
import re

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
E = html.escape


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
    s = open(os.path.join(ROOT, gid, "README.md"), encoding="utf-8").read()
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

GAMES = [
 dict(id="blips", name="Blips", sub="Push the boxes, light the dynamite, collect every coin.",
  pal=("#0a0e16", "#121a28", "#1a2436", "#e6ecf5", "#9aa8bd", "#ffc34d", "#ffe3a3", "#5fb4ff", "#2a3a55", "#18233a"),
  badges=["SOKOBAN + DYNAMITE", "69 LEVELS", "4 LEVEL PACKS", "2 SKINS", "2 PLAYER LEVELS"],
  about="""<p class="lede">Blips is a remake of the DOS game Bips by Bryant Brownell: a sokoban
  style puzzle game with exploding dynamite and coins to collect.</p>""",
  play="""<p>The aim of the game is to collect all the dollar coins in a level. You make pathways to
  them by pushing boxes around, or by blowing them up by pushing them into the dynamite.</p>
  <p>The four level packs of the original Bips games are built in: <b>Bips</b>, <b>Bips Gold</b>,
  <b>Bips Platinum</b> and <b>Bips Gold 2 Players</b>, 69 levels in all. In the 2 player levels you
  control two players and switch between them with A. Your progress is saved per level pack.</p>
  <p>Levels that are bigger than the screen can be looked around in free view.</p>""",
  keys=[("✚", "Menus, options, level packs and the level selector. In game: move the player. In free view: pan around the level"),
        ("A", "Confirm in menus, the level selector and questions. In 2 player levels: switch between the players"),
        ("B", "Back in the options and the level selector. In game: ask to quit to the level selector, or leave free view"),
        ("LB", "Ask to restart the level"),
        ("RB", "Enter or leave free view")],
  extra=[("Features", """<ul>
    <li>4 level packs from the original Bips games with 69 levels</li>
    <li>Adapted graphics over the original gp2x game</li>
    <li>2 skins to choose from: default and black &amp; white</li>
    <li>Sound can be switched on or off</li>
    <li>Free view mode, to look around levels that are bigger than the screen</li>
    <li>Progress per level pack, the options and the chosen skin are saved</li></ul>""")]),

 dict(id="blockdude", name="Blockdude", sub="Pick up the blocks, build your stairs, reach the door.",
  pal=("#0b100c", "#131c15", "#1a261d", "#e6f0e6", "#9db3a0", "#8fd46a", "#cdeeb8", "#7fc8ff", "#2b3d2e", "#172219"),
  badges=["PUZZLE PLATFORMER", "25 LEVELS", "2 LEVEL PACKS", "5 SKINS", "FREE VIEW"],
  about="""<p class="lede">Blockdude is a remake of the TI calculator game by Brandon Sterner and of
  the Blockman game by Soleau Software. Move the player to the exit door by picking up blocks and
  placing them so you can climb your way there.</p>""",
  play="""<p>The aim of the game, in any level, is to move the player to the exit door. You need to
  make a path to the door by picking up blocks and placing them on strategic spots so you can reach
  it. The player automatically climbs onto a block or ground one step higher if you keep moving left
  or right in front of it.</p>
  <p>If the level is bigger than the screen can show, press the right bumper to enter free view and
  pan around the level with the d-pad. Press B or the right bumper again to go back to the
  player.</p>
  <p>After you solve a level, the next level of that level pack is unlocked. There are two packs:
  the 21 levels of Blockman by Soleau Software, and 4 levels by Willems Davy.</p>""",
  keys=[("✚", "Menus and level selector. In game: move left or right, up picks up or drops a block. In free view: pan around the level"),
        ("A", "Confirm. In game: pick up or drop a block"),
        ("B", "Back. In game: ask to quit to the level selector, or leave free view"),
        ("LB", "Ask to restart the level"),
        ("RB", "Enter or leave free view")],
  extra=[("Features", """<ul>
    <li>21 levels from Blockman by Soleau Software and 4 levels by Willems Davy, in 2 level packs</li>
    <li>5 skins to choose from</li>
    <li>Sound can be switched on or off</li>
    <li>Free view mode, to look around levels that are bigger than the screen</li>
    <li>Progress per level pack, the options and the chosen skin are saved</li></ul>""")]),

 dict(id="formula1", name="Formula1", sub="A Game &amp; Watch style LCD racer. Dodge the traffic, beat your high score.",
  pal=("#0d0d0e", "#171719", "#202023", "#ececec", "#a4a4aa", "#ff5a4a", "#ffc1b9", "#d9d9d9", "#36363b", "#1d1d20"),
  badges=["GAME &amp; WATCH STYLE", "LCD RACER", "HIGH SCORE"],
  about="""<p class="lede">Formula 1 Game &amp; Watch is a small, fictive formula 1 game &amp; watch
  style LCD game with high score keeping. The game was first made over a decade ago for a small
  retro game competition, after which it was ported to the gp2x. This version is based on the gp2x
  version, with high scores added.</p>""",
  play="""<p>The aim of the game is to avoid hitting the other traffic coming down the screen, by
  moving your car at the bottom left or right. Every crash costs you one of your chances; the game
  is over when they are gone, and the best score is saved.</p>""",
  keys=[("◀", "Move the car left"),
        ("▶ or B", "Move the car right"),
        ("Any", "Start a new game at the start or game over screen")],
  extra=[]),

 dict(id="mazethingie", name="Mazethingie", sub="A fresh maze every time. Find the way out.",
  pal=("#060708", "#0e1113", "#151a1d", "#e8eef0", "#94a3a8", "#4fd6ff", "#b8efff", "#ff6262", "#25333a", "#121a1e"),
  badges=["MAZE GENERATOR", "10x10 TO 30x30", "NEVER THE SAME"],
  about="""<p class="lede">Mazethingie is a maze generator / game. It was first written to learn how
  to generate mazes for the levels in Waternet.</p>""",
  play="""<p>You are the little box, always starting in the lower right corner of the maze, and you
  need to try and reach the exit in the top left of the mazes you generated.</p>
  <p>Every maze is generated on the spot, so no two are the same. Set the maze width and height on
  the title screen, from 10 up to 30 rooms each. While playing, hold A and use the d-pad to make the
  maze wider, narrower, taller or shorter: that generates a new maze of the new size. The chosen size
  is saved.</p>""",
  keys=[("▲ ▼", "Select in the menu, move the player"),
        ("◀ ▶", "Change the maze width / height in the menu, move the player"),
        ("A", "Confirm in the menu, back to the title screen after solving a maze"),
        ("A + ✚", "Hold A: increase or decrease the maze width &amp; height while playing"),
        ("B", "Back to the title screen")],
  extra=[]),

 dict(id="puztrix", name="Puztrix", sub="Tilt the board. Match the blocks. Clear them all.",
  pal=("#100b06", "#1b130b", "#251a0f", "#f3e7d8", "#b5a08a", "#ffa63d", "#ffd9a8", "#7fc8ff", "#3e2b18", "#21170c"),
  badges=["SLIDING PUZZLE", "80 LEVELS", "5 RETRIES", "HIGH SCORES"],
  about="""<p class="lede">Puztrix is a remake of the Gravnic game from inside the NES game
  Puzznic. Its 80 levels are the original levels of Gravnic.</p>""",
  play="""<p>In each level there are a number of blocks that need to be removed from the board. You
  do this by moving all blocks at once in one of the four directions: any blocks of the same kind
  that end up touching each other are removed. The level is done when all of the blocks are
  removed.</p>
  <p>Each level has a maximum number of moves you can make, and you get 5 retries to complete the
  levels. Once all retries have been used it is Game Over and you have to start a new game. High
  scores are saved.</p>""",
  keys=[("✚", "Select menus and options. While playing, move all blocks in that direction"),
        ("A", "Confirm in a menu. While playing, restart the level, which costs a retry"),
        ("B", "Back in a menu. While playing, go back to the title screen")],
  extra=[]),

 dict(id="puzzleland", name="Puzzle Land", sub="Fill every shape with the pieces you are given. 36 rooms.",
  pal=("#0b0a10", "#15131d", "#1d1a28", "#efeaf5", "#a9a1b8", "#ff9b3d", "#ffd4a8", "#78c5ff", "#332d44", "#1a1724"),
  badges=["SHAPE PUZZLES", "36 ROOMS", "PASSWORDS", "GAME BOY REMAKE"],
  about="""<p class="lede">Puzzle Land is a remake of the Game Boy game Daedalian Opus, known as
  Puzzle Road in Japan. The gameplay and the levels are the same, the graphics and the sounds are
  not. It is a tribute to a game Willems Davy spent endless hours playing as a child.</p>""",
  play="""<p>Every room gives you a shape and a handful of pieces. The aim is to move the pieces into
  place so that the shape is filled completely. Pick a piece up, move it, rotate it and flip it until
  it fits, and drop it where it belongs.</p>
  <p>A room that is filled hands you the password of the next one, so the game can be picked up again
  later from the title screen's password entry. A room selector takes you back to rooms you have
  already reached.</p>""",
  keys=[("✚", "Select menus, options and rooms. While playing, move the hand around, and move the piece that is held"),
        ("A", "Confirm in a menu. While playing, pick the piece under the hand up, or drop the piece that is held"),
        ("B + ▲", "Hold B while playing: rotate the piece"),
        ("B + ◀", "Hold B while playing: flip the piece vertically"),
        ("B + ▶", "Hold B while playing: flip the piece horizontally"),
        ("B", "Back in a menu"),
        ("LB", "While playing, restart the room"),
        ("RB", "Back to the title screen")],
  extra=[]),

 dict(id="rubido", name="Rubido", sub="Jump the pegs. Leave only one.",
  pal=("#070a14", "#0f1424", "#151c33", "#e9edf8", "#9ca6c4", "#ff5c6c", "#ffbfc6", "#7da8ff", "#26304f", "#121831"),
  badges=["PEG SOLITAIRE", "4 DIFFICULTIES", "SAVED BEST"],
  about="""<p class="lede">Rubido is a little chinese checkers or solitaire game with four
  difficulties.</p>""",
  play="""<p>Select a peg on the board and jump over another peg to land on an empty spot: the peg you
  jumped over is removed from the board. Play in such a way that only one peg remains on the board
  at the end. The best number of pegs left is saved for every difficulty.</p>""",
  keys=[("✚", "Up and down in the main menu, left and right in the difficulty screen. In game: move the peg selector"),
        ("A", "Confirm in the menu and the difficulty selector. In game: select the peg under the selector, or deselect it when a peg was already selected"),
        ("B", "Return to the title screen")],
  extra=[("Difficulties", """<div class="tw"><table>
    <thead><tr><th>Difficulty</th><th>Jumps</th><th>The last peg</th></tr></thead>
    <tbody>
      <tr><td class="nm">Very Easy</td><td>Vertically, horizontally and diagonally</td><td>Can be anywhere on the board</td></tr>
      <tr><td class="nm">Easy</td><td>Vertically, horizontally and diagonally</td><td>Must end in the middle of the board</td></tr>
      <tr><td class="nm">Hard</td><td>Vertically and horizontally only</td><td>Can be anywhere on the board</td></tr>
      <tr><td class="nm">Very Hard</td><td>Vertically and horizontally only</td><td>Must end in the middle of the board</td></tr>
    </tbody></table></div>""")]),

 dict(id="sokoban", name="Sokoban", sub="The classic box pusher. Nearly 2000 levels.",
  pal=("#0a0d10", "#12171c", "#192027", "#e8edf1", "#9aa7b3", "#5fd3c0", "#bff2ea", "#ffc069", "#2a3640", "#161d23"),
  badges=["BOX PUSHING", "24 LEVEL PACKS", "~2000 LEVELS", "25-MOVE UNDO", "2 SKINS"],
  about="""<p class="lede">Sokoban is a remake of the classic sokoban game. You as the player need
  to push boxes to specific locations in the level. Once all boxes are pushed to the correct spots
  the level is finished.</p>""",
  play="""<p>Sokoban starts at a main menu, where you choose the level pack you wish to play with left
  and right when the level pack name is selected (it is between "&lt;&gt;" signs). If you are new to
  Sokoban, play the "SokWhole" level pack first since its levels are not so hard to solve.</p>
  <p>When a level pack is loaded the level selector shows up, where you pick the level you wish to
  play if it has been unlocked yet. Solving the last unlocked level unlocks the next one. Your
  progress is saved per level pack.</p>
  <p>Made a wrong push? Hold A to undo moves, up to the last 25. Levels that are bigger than the
  screen can be looked around in free view.</p>""",
  keys=[("✚", "Select menus, options, level packs or levels. Move the player in game, pan around the level in free view"),
        ("A", "Confirm in menus, level selector and questions asked. Hold it in game to undo moves"),
        ("B", "Back in options and level selector, ask to quit to the level selector in game, leave free view"),
        ("LB", "Ask to restart the level"),
        ("RB", "Enter or leave free view")],
  extra=[("Features", """<ul>
    <li>24 built in level packs, made from ascii (.sok) level sets, with nearly 2000 levels</li>
    <li>Levels up to 25x16; levels that are too big are left out</li>
    <li>Undo system for the last 25 moves</li>
    <li>2 skins to choose from: default and black &amp; white</li>
    <li>Sound can be switched on or off</li>
    <li>Free view mode to look around levels that are bigger than the screen</li>
    <li>Progress per level pack, the options and the chosen skin are saved</li></ul>""")]),

 dict(id="waternet", name="Waternet", sub="Connect every pipe and let the water flow.",
  pal=("#06100e", "#0d1b18", "#132622", "#e4f3ef", "#93b3ab", "#4fe0c2", "#b5f5e7", "#6fb4ff", "#21403a", "#10221e"),
  badges=["PIPE PUZZLE", "3 MODES", "375 LEVELS", "ENDLESS RANDOM", "4 SKINS"],
  about="""<p class="lede">Waternet is a puzzle game first written for old consoles and handhelds
  like the Game Boy (Color), Game Gear, Master System, Analogue Pocket and Mega Duck. Its concept is
  based on the net and netslide games from Simon Tatham's puzzle collection.</p>""",
  play="""<p>The aim of the game, in any game mode, is always to connect all pipes so that water can
  flow through them from the water point source. How you do that depends on the game mode, and the
  help section in the main menu explains the rules of each one.</p>
  <p>There are 375 levels, spread over 3 game modes each with 5 difficulties (very easy, easy,
  normal, hard, very hard), 25 levels per difficulty, and a random difficulty that generates never
  ending, random levels for the game mode you chose. Progress, options and the chosen skin are
  saved.</p>""",
  keys=[("✚", "Select menus, options or levels to play; in random mode left or right creates a new level. While playing, move the selector around"),
        ("A", "Confirm in a menu and the level selector, rotate or slide while playing, continue to the next level when a level is solved"),
        ("B", "Back in a menu and the level selector. While playing, pause the game (A resumes, B quits to the level selector). Hold it when a level is solved to see the solved level")],
  extra=[("Game modes", """<div class="tw"><table>
    <thead><tr><th>Mode</th><th>How you connect the pipes</th></tr></thead>
    <tbody>
      <tr><td class="nm">Rotate</td><td>Press A on a pipe to rotate that single pipe</td></tr>
      <tr><td class="nm">Slide</td><td>Press A on the arrows of a row or column: the row or column moves all its pipes in the direction the arrow points at</td></tr>
      <tr><td class="nm">RoSlid</td><td>Slide and Rotate together: A on an arrow slides the row or column, A on a pipe rotates the pipe</td></tr>
    </tbody></table></div>""")]),

 dict(id="znax", name="Znax", sub="Four corners, one colour, the biggest rectangle you can find.",
  pal=("#0c0812", "#17101f", "#20172c", "#f1eaf8", "#ab9fbd", "#c77dff", "#e6c8ff", "#5fe0a0", "#352848", "#1b1426"),
  badges=["ARCADE PUZZLE", "2 TIMER MODES", "HIGH SCORES"],
  about="""<p class="lede">Znax is a remake of a game by Nick Kouvaris: a sort of puzzle / arcade
  game where you select 4 blocks of the same colour as the corners of rectangles as big as you
  can.</p>""",
  play="""<p>Select the 4 blocks of the same colour at the corners of a rectangle, as big as you can.
  All the blocks in that rectangle are erased and replaced by new ones. Keep doing this until the
  time runs out and try to get the highest score you can. High scores are saved per game mode.</p>""",
  keys=[("✚", "Select in the menus. In game: move the cursor"),
        ("A", "Confirm in the menus. In game: select a block"),
        ("B", "Back in the menus, the game type selector and the game")],
  extra=[("Game modes", """<div class="tw"><table>
    <thead><tr><th>Mode</th><th>How it plays</th></tr></thead>
    <tbody>
      <tr><td class="nm">Fixed Timer</td><td>You get no extra time for clearing blocks, only points, so you try to get the highest score in the time given</td></tr>
      <tr><td class="nm">Relative Timer</td><td>Clearing blocks gives you points and extra time as well, so you try to keep gaining time to play longer and score higher</td></tr>
    </tbody></table></div>""")]),
]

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
      <img class="hicon" src="img/gallery/%s-icon.png" alt="%s icon">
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
""" % (gid, name, name, g["sub"],
       "\n".join('          <span class="badge">%s</span>' % b for b in g["badges"]),
       "\n".join('  <a href="#%s">%s</a>' % (i, t) for i, t in toc)))
    out.append("""<section id="start">
  <h2>The game</h2>
  %s
  <div class="grid g2">
    <div><img class="shot" src="img/gallery/%s-1.png" alt="%s title screen"><div class="shotcap">The title screen</div></div>
    <div><img class="shot" src="img/gallery/%s-2.png" alt="%s in game"><div class="shotcap">In game</div></div>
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
""" % (g["about"], gid, name, gid, name, g["play"], keys(g["keys"] + COMMON_KEYS), emu(any(k in ("LB", "RB") for k, _ in g["keys"]))))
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


os.makedirs(os.path.join(ROOT, "docs"), exist_ok=True)
for g in GAMES:
    p = os.path.join(ROOT, "docs", g["id"] + "-guide.html")
    with open(p, "w", encoding="utf-8", newline="\n") as f:
        f.write(page(g))
    print("wrote", p)
