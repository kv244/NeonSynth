# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
"""Draws the manual's cover: docs/images/cover.svg and cover.png (A4 at 300 dpi).

    python docs/figures/cover.py --date "10 November 2026" [--out docs/images]

The cover carries the version (read from CMakeLists.txt) and the release date
(--date; without it, the date already recorded for this version is kept). Both
are written to cover.json, and docs/build_manual.py --check fails when that
version is not the one in CMakeLists.txt, so REDRAW THE COVER ON EVERY VERSION
BUMP, with the new release date.

The screen fills the whole page, with no casing or bezel around it (both covers since v1.18.2;
--bezel draws the old monitor casing). The book's cover is the same picture with its own title:

    python docs/figures/cover.py --out docs/theory/images --version 1.18.2 --date "<date>" \
        --title "THE DSP BEHIND NEONSYNTH" --subtitle "The mathematics and signal processing inside the instrument"

--title is the line after the prompt (upper case), --subtitle the grey line under it, and
--version overrides the version read from CMakeLists.txt (the book's cover shows its
edition). Without them the cover is the manual's.

The picture is the instrument's idea in one image, shown the way the v1.10
editor looks: a CRT terminal. A warm grey casing and bezel frame a dark green
tube; on its glass, a stack of single-cycle waves morphs from sine through
triangle and square to sawtooth, with the 16-step row underneath, all in
phosphor colours with faint scanlines. The app's icon (icon.png at the repository
root) stands beside the NEONSYNTH name, faded to nothing outside its ring. The foot carries
"A project by NeonResearch" with the logo of www.neonresearch.id at its right. The titles are set in VT323 and the
small lines in IBM Plex Mono, the editor's two fonts (both OFL, in fonts/).
Everything is drawn by this script (no stock art); the glow is layered strokes
and the glass a raster gradient, so the SVG has no filters.
"""
import argparse
import json
import pathlib
import re
import sys

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
import numpy as np  # noqa: E402
from matplotlib import font_manager  # noqa: E402
from matplotlib.collections import LineCollection  # noqa: E402
from matplotlib.colors import to_rgb  # noqa: E402
from matplotlib.patches import FancyBboxPatch, PathPatch, Rectangle  # noqa: E402
from matplotlib.path import Path  # noqa: E402
from PIL import Image  # noqa: E402

HERE = pathlib.Path(__file__).resolve().parent
FONTS = HERE.parent.parent / "fonts"
ICON = HERE.parent.parent / "icon.png"      # the app's icon, as CMakeLists.txt gives it to JUCE
ICON_RING = 115 / 256                       # radius of the icon's outer ring, as a share of its width
ICON_MM, ICON_GAP_MM = 27.0, 6.0            # diameter of the ring on the page; space before the name

# The NeonResearch logo, as in the header of www.neonresearch.id (index.html in kv244/neonresearch):
# coordinates and stroke widths in its own 28 x 28 box, y down.
LOGO_GREEN, LOGO_BLUE = "#39ff14", "#70a5fd"
LOGO_MM = 13.0                              # height of the N on the page, over its nodes
LOGO_N = [(5, 22), (5, 6), (23, 22), (23, 6)]
LOGO_CURVE = [(5, 14), (11, 14), (11, 8), (14, 14), (17, 20), (17, 14), (23, 14)]
LOGO_NODES = [(5, 6), (5, 22), (23, 6), (23, 22)]

W_MM, H_MM = 210.0, 297.0
# The editor's palette (CrtTheme.h and NeonStyle.h)
CYAN, MAGENTA, AMBER, GREEN = "#19e6ff", "#ff4fd8", "#ffb319", "#5cff6a"
PHOSPHOR, PHOSPHOR_DIM, PHOSPHOR_GLOW = "#c8ffe6", "#6fae95", "#3dffb0"
SCREEN_CENTRE, SCREEN_EDGE = "#07170f", "#010402"
BEZEL, BEZEL_SHADOW, CASING = "#35302a", "#0f0d0b", "#2a2723"
SCANLINE_STRENGTH = 0.12          # as the editor's overlay
SCANLINE_PITCH_MM = 0.75

plt.rcParams.update({"font.family": "DejaVu Sans", "svg.fonttype": "path", "svg.hashsalt": "neonsynth-cover"})


def font(name):
    """The bundled font file, so the cover looks the same on every machine."""
    path = FONTS / name
    font_manager.fontManager.addfont(str(path))
    return font_manager.FontProperties(fname=str(path))


VT323 = font("VT323-Regular.ttf")
PLEX = font("IBMPlexMono-Regular.ttf")
PLEX_SEMI = font("IBMPlexMono-SemiBold.ttf")


def glow(ax, x, y, color, lw=1.1, alpha=1.0, zorder=3, clip=None):
    for width, a in ((9.0, 0.035), (5.5, 0.07), (3.0, 0.16), (1.0, 1.0)):
        line, = ax.plot(x, y, color=color, lw=lw * width, alpha=a * alpha, solid_capstyle="round",
                        solid_joinstyle="round", zorder=zorder)
        if clip is not None:
            line.set_clip_path(clip)


def glow_text(ax, x, y, text, color, size, fp, halo=PHOSPHOR_GLOW, zorder=50, **kw):
    """Phosphor text: a soft halo of the text drawn wider and fainter behind it (no blur filter)."""
    import matplotlib.patheffects as pe
    t = ax.text(x, y, text, color=color, fontsize=size, fontproperties=fp, zorder=zorder, **kw)
    w = min(size, 30) * 0.5                  # a big title would get a blocky halo from wider strokes
    t.set_path_effects([pe.Stroke(linewidth=w * 0.55, foreground=halo, alpha=0.06),
                        pe.Stroke(linewidth=w * 0.28, foreground=halo, alpha=0.12),
                        pe.Stroke(linewidth=w * 0.10, foreground=halo, alpha=0.25),
                        pe.Normal()])
    return t


def draw_title(fig, ax, cx, y):
    """The icon and the NEONSYNTH name side by side, centred together on cx."""
    t = glow_text(ax, cx, y, "NEONSYNTH", PHOSPHOR, 76, VT323, ha="left", va="center")
    fig.canvas.draw()
    name_w = t.get_window_extent().transformed(ax.transData.inverted()).width
    left = cx - (ICON_MM + ICON_GAP_MM + name_w) / 2
    t.set_x(left + ICON_MM + ICON_GAP_MM)

    # resized to its printed size at 300 dpi, so "none" (which keeps every pixel in the SVG) is
    # also one image pixel per page pixel in the PNG
    side = ICON_MM / (2 * ICON_RING)
    n = round(side / 25.4 * 300)
    icon = np.asarray(Image.open(ICON).convert("RGB").resize((n, n), Image.Resampling.LANCZOS)) / 255.0
    yy, xx = np.mgrid[0:n, 0:n]
    r = np.hypot(xx - (n - 1) / 2, yy - (n - 1) / 2) / n
    alpha = np.clip((0.5 - r) / (0.5 - ICON_RING - 0.005), 0, 1)     # the ring's glow fades into the tube
    ix = left + ICON_MM / 2
    ax.imshow(np.dstack([icon, alpha]), extent=(ix - side / 2, ix + side / 2, y - side / 2, y + side / 2),
              origin="upper", aspect="auto", interpolation="none", zorder=50)


def draw_project_line(fig, ax, right, y):
    """"A project by NeonResearch" with the NeonResearch logo before it, ending at x = right, centred on y."""
    t = glow_text(ax, right, y, "A project by NeonResearch", PHOSPHOR, 9.5, PLEX_SEMI, ha="right", va="center")
    fig.canvas.draw()
    text_left = t.get_window_extent().transformed(ax.transData.inverted()).x0
    k = LOGO_MM / 20.0                               # mm per logo unit: the nodes span y 4..24
    ox, oy = text_left - 4.0 - 25 * k, y + 14 * k    # the nodes' right edge is x = 25

    def at(points):
        return [(ox + px * k, oy - py * k) for px, py in points]

    pt = k * 72 / 25.4                               # a stroke width of 1 logo unit, in points
    n = Path(at(LOGO_N))
    for width, a in ((3.0, 0.06), (2.2, 0.10), (1.5, 0.18), (1.0, 1.0)):    # the page's soft green glow
        ax.add_patch(PathPatch(n, facecolor="none", edgecolor=LOGO_GREEN, linewidth=2.2 * pt * width, alpha=a,
                               capstyle="round", joinstyle="round", zorder=50))
    curve = Path(at(LOGO_CURVE), [Path.MOVETO] + [Path.CURVE4] * 6)
    # matplotlib scales a dash pattern by the line width: 2 units on, 2 off, as on the page
    ax.add_patch(PathPatch(curve, facecolor="none", edgecolor=LOGO_BLUE, linewidth=1.4 * pt,
                           linestyle=(0, (2 / 1.4, 2 / 1.4)), capstyle="round", zorder=51))
    for c in at(LOGO_NODES):
        ax.add_patch(plt.Circle(c, 2 * k, facecolor=LOGO_GREEN, edgecolor="none", zorder=52))
    ax.add_patch(plt.Circle(at([(14, 14)])[0], 1.5 * k, facecolor=LOGO_BLUE, edgecolor="none", zorder=52))


def wave(kind, ph):
    """One of the four shapes at phase ph (cycles), range -1..1."""
    t = ph % 1.0
    if kind == 0:
        return np.sin(2 * np.pi * t)
    if kind == 1:
        return 1 - 4 * np.abs(((t + 0.25) % 1.0) - 0.5)
    if kind == 2:
        return np.where(t < 0.5, 1.0, -1.0)
    return 2 * ((t + 0.5) % 1.0) - 1


def mix(c0, c1, u):
    a, b = np.array(to_rgb(c0)), np.array(to_rgb(c1))
    return tuple(a + (b - a) * u)


def spaced(text):
    return " ".join(text)          # wide, technical letter-spacing


def draw(out_dir, version, date, title="USER MANUAL",
         subtitle="A learning synthesizer: hear a waveform, see it, shape it", bleed=False):
    fig = plt.figure(figsize=(W_MM / 25.4, H_MM / 25.4))
    ax = fig.add_axes([0, 0, 1, 1])
    ax.set_xlim(0, W_MM)
    ax.set_ylim(0, H_MM)
    ax.axis("off")
    cx = W_MM / 2

    if bleed:
        # the screen fills the page, edge to edge, with no casing or bezel around it, and the
        # picture spreads out to use the room (both covers since v1.18.2; --bezel for the old look)
        bz = None
        gl = (0.0, 0.0, W_MM, H_MM)
        y = {"title": 262.0, "rule": 245.0, "prompt": 235.0, "sub": 224.0, "top": 204.0,
             "bottom": 82.0, "amp": 7.0, "steps": 46.0, "author": 27.0, "line": 21.0, "inset": 16.0}
        rounding = 0
    else:
        # the casing fills the page; the bezel sits on it with a dark rim, the glass inside that
        ax.add_patch(Rectangle((0, 0), W_MM, H_MM, facecolor=CASING, edgecolor="none", zorder=0))
        bz = (9.0, 24.0, W_MM - 9.0, H_MM - 9.0)                     # x0, y0, x1, y1 of the bezel
        ax.add_patch(FancyBboxPatch((bz[0], bz[1]), bz[2] - bz[0], bz[3] - bz[1],
                                    boxstyle="round,pad=0,rounding_size=9", facecolor=BEZEL,
                                    edgecolor=BEZEL_SHADOW, linewidth=3.0, zorder=1))
        # a lighter top edge and a darker bottom edge give the bezel some depth
        ax.plot([bz[0] + 9, bz[2] - 9], [bz[3] - 1.2, bz[3] - 1.2], color="#4a443c", lw=1.2, zorder=1.5)
        ax.plot([bz[0] + 9, bz[2] - 9], [bz[1] + 1.2, bz[1] + 1.2], color="#221f1b", lw=1.6, zorder=1.5)
        gl = (bz[0] + 11.0, bz[1] + 11.0, bz[2] - 11.0, bz[3] - 11.0)    # the glass
        y = {"title": 247.0, "rule": 231.5, "prompt": 222.0, "sub": 211.5, "top": 192.0,
             "bottom": 84.0, "amp": 5.8, "steps": 52.0, "author": 43.0, "line": 38.0, "inset": 10.0}
        rounding = 7

    gw, gh = gl[2] - gl[0], gl[3] - gl[1]
    if not bleed:
        glass = FancyBboxPatch((gl[0], gl[1]), gw, gh, boxstyle=f"round,pad=0,rounding_size={rounding}",
                               facecolor="none", edgecolor=BEZEL_SHADOW, linewidth=2.2, zorder=30)
        ax.add_patch(glass)
    clip = FancyBboxPatch((gl[0], gl[1]), gw, gh, boxstyle=f"round,pad=0,rounding_size={rounding}",
                          facecolor="none", edgecolor="none", transform=ax.transData)
    ins = y["inset"]

    # the tube: a radial gradient, brightest in the middle, almost black at the corners
    ny, nx = 280, 200
    yy, xx = np.mgrid[0:ny, 0:nx]
    d = np.hypot((xx / (nx - 1) - 0.5) / 0.5, (yy / (ny - 1) - 0.5) / 0.5) / np.sqrt(2)
    d = np.clip(d, 0, 1) ** 1.4
    c0, c1 = np.array(to_rgb(SCREEN_CENTRE)), np.array(to_rgb(SCREEN_EDGE))
    tube = c0 + (c1 - c0) * d[:, :, None]
    im = ax.imshow(tube, extent=(gl[0], gl[2], gl[1], gl[3]), origin="lower", aspect="auto",
                   interpolation="bicubic", zorder=2)
    im.set_clip_path(clip)

    # a faint graticule, as behind the scope
    for gx in np.arange(gl[0] + 12, gl[2] - 6, 12.0):
        ln, = ax.plot([gx, gx], [gl[1], gl[3]], color=PHOSPHOR_GLOW, lw=0.35, alpha=0.05, zorder=3)
        ln.set_clip_path(clip)
    for gy in np.arange(gl[1] + 12, gl[3] - 6, 12.0):
        ln, = ax.plot([gl[0], gl[2]], [gy, gy], color=PHOSPHOR_GLOW, lw=0.35, alpha=0.05, zorder=3)
        ln.set_clip_path(clip)

    # title block: the editor's header and a terminal prompt
    draw_title(fig, ax, cx, y["title"])
    glow(ax, [gl[0] + ins + 8, gl[2] - ins - 8], [y["rule"], y["rule"]], PHOSPHOR_GLOW, lw=0.5, alpha=0.7, zorder=40, clip=clip)
    glow_text(ax, gl[0] + ins + 8, y["prompt"], f"> {title}", CYAN, 26, VT323, halo=CYAN, ha="left", va="center")
    glow_text(ax, gl[0] + ins + 8, y["sub"], subtitle,
              PHOSPHOR_DIM, 9.0, PLEX, halo=PHOSPHOR_GLOW, ha="left", va="center")

    # the stack: sine -> triangle -> square -> sawtooth, cyan through magenta to amber
    rows, top, bottom = 28, y["top"], y["bottom"]
    x = np.linspace(gl[0] + ins, gl[2] - ins, 1600)
    s = (x - x[0]) / (x[-1] - x[0])
    window = np.sin(np.pi * s) ** 1.6                    # lines lie flat at the edges
    ph = (s - 0.5) * 3.0                                 # three cycles across the screen
    for r in range(rows):
        u = r / (rows - 1) * 3.0                         # 0..3 through the four shapes
        k = min(int(u), 2)
        f = u - k
        f = f * f * (3 - 2 * f)                          # ease between shapes
        w = (1 - f) * wave(k, ph) + f * wave(k + 1, ph)
        base = top + (bottom - top) * r / (rows - 1)
        color = mix(CYAN, MAGENTA, u / 1.5) if u < 1.5 else mix(MAGENTA, AMBER, (u - 1.5) / 1.5)
        strong = (r % 9 == 0)                            # the four pure shapes stand out
        glow(ax, x, base + w * window * y["amp"], color, lw=1.2 if strong else 0.55,
             alpha=1.0 if strong else 0.62, zorder=5 + r)   # inside the glass: no clip, so
                                                                                  # the SVG keeps simplified paths

    for r, name in ((0, "SINE"), (9, "TRIANGLE"), (18, "SQUARE"), (27, "SAWTOOTH")):
        base = top + (bottom - top) * r / (rows - 1)
        glow_text(ax, gl[2] - ins + 4, base + 1.5, name, PHOSPHOR_DIM, 13, VT323, ha="right", va="bottom",
                  zorder=45)

    # the 16-step row, as the sequencer draws it: every other step on, the playing step inverted
    n, gap = 16, 2.0
    size = (gw - 2 * ins - (n - 1) * gap) / n
    x0, ys = gl[0] + ins, y["steps"]
    notes = ["C3", "C3", "C4", "C3", "D#3", "A3", "G3", "A#3", "C3", "C3", "C4", "C3", "F3", "F3", "G3", "D#3"]
    for i in range(n):
        on, playing = i % 2 == 0, i == 8
        xi = x0 + i * (size + gap)
        face = AMBER if playing else (mix("#000000", AMBER, 0.16) if on else "none")
        ax.add_patch(Rectangle((xi, ys), size, size * 1.3, linewidth=0.8 if on else 0.5,
                               edgecolor=AMBER, facecolor=face, alpha=1.0 if on else 0.35, zorder=45))
        ink = SCREEN_EDGE if playing else AMBER
        ax.text(xi + size / 2, ys + size * 0.72, notes[i], color=ink, fontsize=10.5, fontproperties=VT323,
                ha="center", va="center", alpha=1.0 if on else 0.45, zorder=46)
    glow_text(ax, gl[0] + ins, ys + size * 1.3 + 3.5, "> SEQUENCER", AMBER, 13, VT323, halo=AMBER,
              ha="left", va="bottom", zorder=46)

    # author, version and date: terminal lines at the foot of the screen, with a cursor
    glow_text(ax, gl[0] + ins, y["author"], "RAZVAN JULIAN PETRESCU / NEONRESEARCH", PHOSPHOR, 8.5, PLEX_SEMI,
              ha="left", va="center")
    line = f"VERSION {version}  ·  {date.upper()}"
    t = glow_text(ax, gl[0] + ins, y["line"], line, CYAN, 8.5, PLEX_SEMI, halo=CYAN, ha="left", va="center")
    fig.canvas.draw()
    bb = t.get_window_extent().transformed(ax.transData.inverted())
    ax.add_patch(Rectangle((bb.x1 + 1.2, y["line"] - 1.6), 1.9, 3.2, facecolor=PHOSPHOR, edgecolor="none", zorder=50))

    draw_project_line(fig, ax, gl[2] - ins, (y["author"] + y["line"]) / 2)

    # scanlines and the glass: faint dark lines across the tube, a soft sheen at the top left
    lines = [[(gl[0], y), (gl[2], y)] for y in np.arange(gl[1], gl[3], SCANLINE_PITCH_MM)]
    sl = LineCollection(lines, colors=[(0, 0, 0, SCANLINE_STRENGTH * 2.2)], linewidths=0.9, zorder=60)
    sl.set_clip_path(clip)
    ax.add_collection(sl)
    sy, sx = np.mgrid[0:100, 0:70]
    r = np.hypot((sx / 69 - 0.18) / 0.55, (sy / 99 - 0.86) / 0.40)
    sheen = np.zeros((100, 70, 4))
    sheen[:, :, :3] = to_rgb("#b4ffdc")
    sheen[:, :, 3] = 0.07 * np.clip(1 - r, 0, 1) ** 2
    im = ax.imshow(sheen, extent=(gl[0], gl[2], gl[1], gl[3]), origin="lower", aspect="auto",
                   interpolation="bicubic", zorder=61)
    im.set_clip_path(clip)

    # the casing below the bezel: a name plate and a power light
    if bz is not None:
        _casing(ax, bz)

    out_dir.mkdir(parents=True, exist_ok=True)
    fig.savefig(out_dir / "cover.svg", metadata={"Date": None, "Creator": None})
    fig.savefig(out_dir / "cover.png", dpi=300, metadata={"Software": None})
    plt.close(fig)


def _casing(ax, bz):
    ax.text(bz[0] + 6, 12.5, "NEONSYNTH", color="#8a8276", fontsize=11, fontproperties=VT323,
            ha="left", va="center", zorder=5)
    lx = bz[2] - 8
    for rad, a in ((2.6, 0.08), (1.8, 0.18), (1.1, 1.0)):
        ax.add_patch(plt.Circle((lx, 12.5), rad, color=GREEN, alpha=a, zorder=5, linewidth=0))
    for i in range(6):                                  # vent slots
        ax.add_patch(FancyBboxPatch((bz[2] - 62 + i * 7.5, 10.8), 4.5, 3.4,
                                    boxstyle="round,pad=0,rounding_size=1.2", facecolor=BEZEL_SHADOW,
                                    edgecolor="none", alpha=0.7, zorder=5))


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", type=pathlib.Path, default=HERE.parent / "images")
    ap.add_argument("--date", help='release date as printed, e.g. "10 November 2026"')
    ap.add_argument("--title", default="USER MANUAL", help="the line after the prompt, upper case")
    ap.add_argument("--subtitle", default="A learning synthesizer: hear a waveform, see it, shape it",
                    help="the grey line under the title")
    ap.add_argument("--version", help="version to print (default: the one in CMakeLists.txt)")
    ap.add_argument("--bezel", action="store_true",
                    help="draw the monitor's casing and bezel around the screen (the covers before v1.18.2)")
    a = ap.parse_args()
    cmake = (HERE.parent.parent / "CMakeLists.txt").read_text(encoding="utf-8")
    version = a.version or re.search(r"project\(NeonSynth VERSION\s+(\d+\.\d+\.\d+)", cmake).group(1)
    info = a.out / "cover.json"
    date = a.date
    if not date and info.exists():
        old = json.loads(info.read_text(encoding="utf-8"))
        date = old["release_date"] if old.get("version") == version else None
    if not date:
        sys.exit(f"cover: give the release date of v{version} with --date")
    draw(a.out, version, date, a.title, a.subtitle, not a.bezel)
    info.write_text(json.dumps({"version": version, "release_date": date}, indent=2) + "\n", encoding="utf-8")
    print(f"wrote cover.svg, cover.png and cover.json (v{version}, {date})")
