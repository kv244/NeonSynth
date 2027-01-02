# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
"""Draws the covers of the user manual and of Volume 2: cover.svg and cover.png.

    python docs/figures/cover.py --date "9 January 2027"                        # the user manual's
    python docs/figures/cover.py --book --version 1.18.4 --date "9 January 2027"   # Volume 2's

The cover carries the version (read from CMakeLists.txt; --version overrides it, for the book's
edition) and the release date (--date; without it, the date already recorded for this version is
kept). Both are written to cover.json, and the two builders' --check fails when that version is not
the current one, so REDRAW BOTH COVERS ON EVERY VERSION BUMP, with the new release date.

--title is the line after the prompt (upper case) and --subtitle the small line under it.

For a printed copy, one sheet with the back cover, the spine and the front cover, 3 mm of bleed on
every side and the trim marked in the PDF:

    python docs/figures/cover.py --date "<date>" --sheet sheet.pdf --pages 184 [--spine 11.5]

--spine is the spine's width in mm, as the print shop gives it. Without it the width is estimated
from the page count. This writes the sheet only, not the cover.

The picture is drawn by cover_art.py. The app's icon (icon.png at the repository root) stands beside
the NEONSYNTH name, faded to nothing outside its ring, and the foot carries "A project by
NeonResearch" with the logo of www.neonresearch.id. The titles are set in VT323 and the small lines
in IBM Plex Mono, the editor's two fonts (both OFL, in fonts/). This file holds what every layer of
the cover uses, and the command.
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
from matplotlib.colors import to_rgb  # noqa: E402
from matplotlib.patches import PathPatch  # noqa: E402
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


TITLES = {"manual": ("USER MANUAL", "A learning synthesizer: hear a waveform, see it, shape it"),
          "book": ("THE DSP BEHIND NEONSYNTH", "The mathematics and signal processing inside the instrument")}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--book", action="store_true", help="draw Volume 2's cover instead of the user manual's")
    ap.add_argument("--out", type=pathlib.Path, help="folder to write to (default: the book's own images folder)")
    ap.add_argument("--date", help='release date as printed, e.g. "10 November 2026"')
    ap.add_argument("--title", help="the line after the prompt, upper case")
    ap.add_argument("--subtitle", help="the small line under the title")
    ap.add_argument("--version", help="version to print (default: the one in CMakeLists.txt)")
    ap.add_argument("--sheet", type=pathlib.Path, help="write a printer's sheet (back, spine, front) to this PDF instead")
    ap.add_argument("--pages", type=int, help="with --sheet: the number of pages of the printed book")
    ap.add_argument("--spine", type=float, help="with --sheet: the spine's width in mm")
    a = ap.parse_args()
    kind = "book" if a.book else "manual"
    out = a.out or (HERE.parent / "theory" / "images" if a.book else HERE.parent / "images")
    title, subtitle = a.title or TITLES[kind][0], a.subtitle or TITLES[kind][1]
    cmake = (HERE.parent.parent / "CMakeLists.txt").read_text(encoding="utf-8")
    version = a.version or re.search(r"project\(NeonSynth VERSION\s+(\d+\.\d+\.\d+)", cmake).group(1)
    info = out / "cover.json"
    date = a.date
    if not date and info.exists():
        old = json.loads(info.read_text(encoding="utf-8"))
        date = old["release_date"] if old.get("version") == version else None
    if not date:
        sys.exit(f"cover: give the release date of v{version} with --date")
    import cover_art                                 # here, because it imports this file
    words = (title, subtitle, version, date)
    if a.sheet:
        if not (a.pages or a.spine):
            sys.exit("cover: --sheet needs --pages or --spine")
        spine = cover_art.sheet(a.sheet, kind, words, a.spine or a.pages * cover_art.PAGE_MM)
        print(f"wrote {a.sheet} (v{version}, {date}, spine {spine:.1f} mm)")
        return
    out.mkdir(parents=True, exist_ok=True)
    cover_art.cover(out, kind, words)
    info.write_text(json.dumps({"version": version, "release_date": date}, indent=2) + "\n", encoding="utf-8")
    print(f"wrote cover.svg, cover.png and cover.json (v{version}, {date})")


if __name__ == "__main__":
    main()
