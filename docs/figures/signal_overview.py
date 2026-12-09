# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""Figure 20: the signal flow at a glance (explanatory schematic, v1.16.5).

A one-page overview for "Finding your way around": the stages a note passes through, in the
order the code runs them, and where each source of movement acts. Figure 10 (signal_flow.py)
is the detailed version. Checked against the v1.16.5 source:

- per voice, NeonSynthVoice::renderSamples(): the source (its phase offset by FM and by the
  -> PITCH route), then for Oscillator and Random CHOP -> noise -> fold, then the ring
  modulator, velocity x the amp envelope, the + of the -> DELAY return, drive and the filter
  (bypassed together by ON), the feedback tap, and the pitch-based pan;
- on the sum, NeonSynthProcessor::processBlock() and renderOutputStage(): CHARACTER, the LFO's
  tremolo (Modulation::applyAmplitude), then chorus -> echo -> reverb, GAIN and the soft clipper.

Run from the repository root:

    python3 docs/figures/signal_overview.py [out_dir]     (default docs/images)

Writes fig20-signal-overview.svg and .png in the house style (figstyle.py).
"""
import sys
from pathlib import Path

import matplotlib.patches as mp

sys.path.insert(0, str(Path(__file__).resolve().parent))
import figstyle as fs  # noqa: E402

W, H = 160.0, 106.0          # mm; the axes use millimetres as data units
SMALL, BODY = 6.0, 7.0       # pt
FB = "#c8442a"               # the feedback routes (as in figure 10)
FX = "#6a46c8"               # the effects (as in figure 10)
MOD = fs.ACCENT              # movement: LFO, wheels, aftertouch
VEL = fs.AMBER               # velocity and the envelopes


def box(ax, x, y, w, h, title, lines=(), edge=fs.INK, fill="white", size=BODY):
    ax.add_patch(mp.FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0,rounding_size=1.2",
                                   linewidth=0.8, edgecolor=edge, facecolor=fill))
    top = y + h / 2 + (len(lines) * 2.6) / 2
    ax.text(x + w / 2, top, title, ha="center", va="center", fontsize=size, fontweight="bold", color=fs.INK)
    for i, line in enumerate(lines):
        ax.text(x + w / 2, top - 2.9 * (i + 1), line, ha="center", va="center", fontsize=SMALL, color=fs.INK)


def arrow(ax, pts, color=fs.INK, dashed=False):
    xs, ys = zip(*pts)
    ls = (0, (2.5, 1.5)) if dashed else "-"
    if len(pts) > 2:
        ax.plot(xs[:-1], ys[:-1], color=color, lw=0.8, linestyle=ls, solid_capstyle="butt")
    ax.annotate("", xy=pts[-1], xytext=pts[-2],
                arrowprops=dict(arrowstyle="-|>,head_length=0.55,head_width=0.3", mutation_scale=8, color=color,
                                lw=0.8, linestyle="-", shrinkA=0, shrinkB=0))
    if dashed and len(pts) == 2:
        ax.plot(xs, ys, color=color, lw=0.8, linestyle=ls)


def tap_marker(ax, x, y):
    """A small black diamond: where a display reads the sound (v1.17.3)."""
    ax.add_patch(mp.RegularPolygon((x, y), 4, radius=1.3, orientation=0, facecolor=fs.INK,
                                   edgecolor="white", linewidth=0.4, zorder=7))


def tags(ax, x, y, items):
    """Who moves a stage: one short line per item, in that item's colour, top down from y."""
    for i, (text, color) in enumerate(items):
        ax.text(x, y - 2.8 * i, text, ha="center", va="top", fontsize=SMALL, color=color)


def draw():
    fig = fs.figure(H)
    ax = fig.add_axes([0, 0, 1, 1])
    ax.set_xlim(0, W)
    ax.set_ylim(0, H)
    ax.axis("off")

    # --- Each voice --------------------------------------------------------------------------
    ax.add_patch(mp.FancyBboxPatch((1.5, 52), 156, 52, boxstyle="round,pad=0,rounding_size=2",
                                   linewidth=0.8, edgecolor=fs.GREY, facecolor="none", linestyle=(0, (4, 2))))
    ax.text(3.5, 101.0, "Each voice (one note; up to 16)", fontsize=BODY, fontweight="bold", color=fs.INK, va="center")

    y, h = 74, 14
    box(ax, 3, y, 26, h, "SOURCE", ["Oscillator, Random,", "Sample or Granular"])
    box(ax, 33, y, 24, h, "SHAPE", ["CHOP → NOISE", "→ FOLD"])
    box(ax, 61, y, 20, h, "RING", ["× sine carrier", "(MIX)"])
    box(ax, 85, y, 22, h, "AMP", ["envelope", "× velocity"])
    box(ax, 111, y, 22, h, "FILTER", ["DRIVE, mode,", "CUTOFF, RES"])
    box(ax, 137, y, 19, h, "PAN", ["by pitch", "(WIDTH)"])
    for x0, x1 in [(29, 33), (57, 61), (81, 85), (107, 111), (133, 137)]:
        arrow(ax, [(x0, y + h / 2), (x1, y + h / 2)])
    # FM: the ring's carrier also offsets the source's phase (Oscillator and Random).
    arrow(ax, [(71, y + h), (71, y + h + 3.5), (22, y + h + 3.5), (22, y + h)], color=fs.INK)
    ax.text(46.5, y + h + 4.6, "FM: the carrier moves the phase (INDEX)", ha="center", fontsize=SMALL, color=fs.INK)

    # The feedback tap after the filter, and its three routes (FEEDBACK page).
    tap = (134.9, y + h / 2)
    ax.add_patch(mp.Circle(tap, 0.9, facecolor=FB, edgecolor=FB, zorder=5))
    arrow(ax, [(tap[0], y), (tap[0], 70), (12, 70), (12, y)], color=FB)
    ax.text(73, 68.2, "feedback from after the filter: → PITCH (source phase), → FOLD, → DELAY (into AMP's output);"
            " amounts × VEL and LFO FEEDBACK", ha="center", fontsize=SMALL, color=FB, va="top")

    # v1.17.3: where the SHAPE strip's HEARD line reads (after the filter and AT -> AMP, before the pan).
    tap_marker(ax, 135.0, y + h / 2 + 2.4)
    ax.plot([135.0, 135.0], [y + h / 2 + 2.4, y + h + 2.5], color=fs.INK, lw=0.5)
    ax.text(156.0, y + h + 3.4, "HEARD (SHAPE strip)", ha="right", va="center", fontsize=SMALL, color=fs.INK,
            fontweight="bold")

    # Who moves each voice stage.
    top = 64.5
    tags(ax, 16, top, [("pitch: GLIDE, PITCH env.,", VEL), ("LFO PITCH, bend,", MOD),
                       ("mod wheel, AT VIBRATO", MOD)])
    tags(ax, 45, top, [("Oscillator and", fs.GREY), ("Random only;", fs.GREY), ("FOLD DRIVE + VEL,", VEL), ("→ FOLD feedback", FB)])
    tags(ax, 71, top, [("INDEX + VEL", VEL), ("(FM, Oscillator", VEL), ("and Random)", VEL)])
    tags(ax, 96, top, [("AMP VEL", VEL)])
    tags(ax, 122, top, [("filter env., VEL,", VEL), ("LFO CUTOFF,", MOD), ("AT → CUTOFF", MOD)])
    tags(ax, 146.5, top, [("AT → AMP", MOD), ("(after the feedback", MOD), ("tap, before HEARD)", MOD)])

    # --- The mix: once for all voices ---------------------------------------------------------
    ax.text(15, 44.0, "All voices together", fontsize=BODY, fontweight="bold", color=fs.INK, va="center")
    y2, h2, w2 = 27, 13, 17.5
    stages = [("SUM", ["voices"], fs.INK), ("CHARACTER", ["(MIX)"], fs.INK), ("TREMOLO", ["LFO AMP"], MOD),
              ("CHORUS", ["(MIX)"], FX), ("ECHO", ["(MIX)"], FX), ("REVERB", ["(MIX)"], FX),
              ("GAIN", ["fader"], fs.INK), ("CLIPPER", ["soft"], fs.INK)]
    gap = (W - 6 - len(stages) * w2) / (len(stages) - 1)
    xs = [3 + i * (w2 + gap) for i in range(len(stages))]
    for x, (title, lines, edge) in zip(xs, stages):
        box(ax, x, y2, w2, h2, title, lines, edge=edge, size=6.2 if len(title) > 8 else BODY)
    for a, b in zip(xs, xs[1:]):
        arrow(ax, [(a + w2, y2 + h2 / 2), (b, y2 + h2 / 2)])
    arrow(ax, [(156, y + h / 2), (158.8, y + h / 2), (158.8, 47.5), (3 + w2 / 2, 47.5), (3 + w2 / 2, y2 + h2)])
    box(ax, xs[-1] - 2, 6, w2 + 4, 10, "OUTPUT", ["and displays"], fill=fs.LIGHT)
    arrow(ax, [(xs[-1] + w2 / 2, y2), (xs[-1] + w2 / 2, 16)])
    # v1.17.3: the SCOPE and SPECTRUM read the output, after CHARACTER, tremolo, the effects, GAIN and the clipper.
    tap_marker(ax, xs[-1] + w2 / 2, 21.5)
    ax.text(xs[-1] + w2 / 2 - 2.2, 21.5, "SCOPE, SPECTRUM", ha="right", va="center", fontsize=SMALL, color=fs.INK,
            fontweight="bold")

    # Legend.
    for i, (text, color) in enumerate([("velocity, envelopes", VEL), ("LFO, wheels, aftertouch", MOD),
                                       ("feedback", FB), ("effects (FX page)", FX)]):
        ax.add_patch(mp.Rectangle((3 + i * 33, 11), 3, 2, facecolor=color, edgecolor=color))
        ax.text(7 + i * 33, 12, text, fontsize=SMALL, color=fs.INK, va="center")
    ax.text(3, 6.5, "Most stages are skipped while at their neutral setting (a MIX or an amount at 0).", fontsize=SMALL,
            color=fs.GREY, va="center")
    return fig


def main():
    out = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[1] / "images"
    print("wrote", fs.save(draw(), out, "fig20-signal-overview"))


if __name__ == "__main__":
    main()
