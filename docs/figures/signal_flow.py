# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""Figure 10: the signal path (explanatory schematic, v1.15.0).

Drawn from the source, not from audio: every box names a stage in the order
NeonSynthProcessor::processBlock() and NeonSynthVoice::renderSamples() run
them. Run from the repository root:

    python3 docs/figures/signal_flow.py [out_dir]     (default docs/images)

Writes fig10-signal-path.svg and .png in the house style (figstyle.py).
"""
import sys
from pathlib import Path

import matplotlib.patches as mp

sys.path.insert(0, str(Path(__file__).resolve().parent))
import figstyle as fs  # noqa: E402

W, H = 160.0, 112.0          # mm; the axes use millimetres as data units
SMALL, BODY = 6.0, 7.0       # pt
FB = "#c8442a"                # v1.14.0: the feedback routes (the FEEDBACK page's red-orange, darkened for print)
FX = "#6a46c8"                # v1.15.0: the effects and the pitch envelope (the FX page's violet, darkened for print)


def box(ax, x, y, w, h, title, lines=(), edge=fs.INK, fill="white", bold=True, dashed=False):
    ax.add_patch(mp.FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0,rounding_size=1.2",
                                   linewidth=0.8, edgecolor=edge, facecolor=fill,
                                   linestyle=(0, (3, 2)) if dashed else "-"))
    n = len(lines)
    top = y + h / 2 + (n * 2.6) / 2
    ax.text(x + w / 2, top, title, ha="center", va="center", fontsize=BODY,
            fontweight="bold" if bold else "normal", color=fs.INK)
    for i, line in enumerate(lines):
        ax.text(x + w / 2, top - 2.9 * (i + 1), line, ha="center", va="center",
                fontsize=SMALL, color=fs.INK)
    return (x, y, w, h)


def arrow(ax, pts, color=fs.INK, dashed=False, lw=0.8):
    """A polyline through pts with an arrowhead at the end."""
    xs, ys = zip(*pts)
    ls = (0, (2.5, 1.5)) if dashed else "-"
    if len(pts) > 2:
        ax.plot(xs[:-1], ys[:-1], color=color, lw=lw, linestyle=ls, solid_capstyle="butt")
    ax.annotate("", xy=pts[-1], xytext=pts[-2],
                arrowprops=dict(arrowstyle="-|>,head_length=0.55,head_width=0.3", mutation_scale=8, color=color,
                                lw=lw, linestyle="-", shrinkA=0, shrinkB=0))
    if dashed and len(pts) == 2:
        ax.plot(xs, ys, color=color, lw=lw, linestyle=ls)


def label(ax, x, y, text, color=fs.GREY, ha="left", size=SMALL, style="normal", weight="normal"):
    ax.text(x, y, text, ha=ha, va="center", fontsize=size, color=color, style=style, fontweight=weight)


def tap_marker(ax, x, y):
    """A small black diamond: where a display reads the sound (v1.17.3)."""
    ax.add_patch(mp.RegularPolygon((x, y), 4, radius=1.3, orientation=0, facecolor=fs.INK,
                                   edgecolor="white", linewidth=0.4, zorder=7))


def draw():
    fig = fs.figure(H)
    ax = fig.add_axes([0, 0, 1, 1])
    ax.set_xlim(0, W)
    ax.set_ylim(0, H)
    ax.axis("off")
    MOD = fs.ACCENT

    # --- Top: notes in, and the shared modulation ---------------------------------------------
    box(ax, 2, 99, 26, 8, "Keyboard MIDI")
    box(ax, 2, 88, 26, 8, "Step sequencer")
    box(ax, 33, 92, 27, 10, "MIDI routing", ["keyboard ch. 1, HOLD;", "sequencer ch. 16"])
    box(ax, 64, 92, 30, 10, "Voice allocation", ["up to 16 voices", "(VOICES limit, 1 = mono)"])
    arrow(ax, [(28, 103), (30.5, 103), (30.5, 98.5), (33, 98.5)])
    arrow(ax, [(28, 92), (30.5, 92), (30.5, 95.5), (33, 95.5)])
    arrow(ax, [(60, 97), (64, 97)])

    # v1.12.0: CUSTOM's 32 wavetables, built off the audio thread from the HARMONICS view or a
    # drawn cycle, handed to every voice's oscillator once per block (lock-free triple buffer).
    box(ax, 34, 83.5, 28, 7, "CUSTOM tables", ["32 harmonics, lock-free"])
    arrow(ax, [(37, 83.5), (37, 71.5), (34, 71.5)], color=fs.GREY)

    box(ax, 101, 88, 57, 19, "Modulation, once per block", ["LFO: 5 shapes, free or synced", "pitch bend, mod-wheel vibrato (MIDI)",
                                                            "→ pitch ratio, LFO cutoff, tremolo"],
        edge=MOD)

    # --- Middle: one voice ---------------------------------------------------------------------
    ax.add_patch(mp.FancyBboxPatch((2, 30), 156, 52, boxstyle="round,pad=0,rounding_size=2",
                                   linewidth=0.8, edgecolor=fs.GREY, facecolor="none",
                                   linestyle=(0, (4, 2))))
    label(ax, 4, 79.3, "Each voice (one note)", color=fs.INK, weight="bold", size=BODY)
    arrow(ax, [(79, 92), (79, 82)])

    # sources
    box(ax, 6, 64, 28, 9, "Oscillator", ["BLEP / CUSTOM tables,", "NAIVE, FM (phase)"])
    box(ax, 6, 53, 28, 9, "Random", ["16 steps, FM (phase)"])
    box(ax, 6, 42, 28, 9, "Sample", ["3 rate-reduced copies"])
    box(ax, 6, 31.5, 28, 9, "Granular", ["up to 32 grains"])
    label(ax, 40, 77.8, "pitch × pitch ratio (all four sources; GLIDE per voice)", color=MOD)
    label(ax, 112, 77.8, "× pitch env. (v1.15)", color=FX)
    arrow(ax, [(110, 88), (110, 76), (20, 76), (20, 73)], color=MOD, dashed=True)

    # sculpting: Oscillator and Random only
    box(ax, 44, 60, 15, 8, "CHOP", ["steps"])
    box(ax, 63, 60, 17, 8, "Noise", ["equal power"])
    box(ax, 84, 60, 19, 8, "Fold", ["2× oversampled"])
    arrow(ax, [(34, 68.5), (39, 68.5), (39, 64), (44, 64)])
    ax.plot([34, 39, 39], [57.5, 57.5, 64], color=fs.INK, lw=0.8)   # joins the oscillator's line
    arrow(ax, [(59, 64), (63, 64)])
    arrow(ax, [(80, 64), (84, 64)])
    label(ax, 44, 70.5, "Oscillator and Random only", style="italic")

    # the per-voice chain
    # v1.13.0: RING, a per-voice sine carrier (RATIO x pitch, or HZ), multiplies every source;
    # the same carrier drives FM, the phase offset of the Oscillator and Random (noted in their boxes).
    box(ax, 41, 40, 22, 11, "Ring (MIX)", ["× sine carrier;", "it also drives FM"], edge=fs.INK)
    box(ax, 66, 40, 18, 11, "Velocity ×", ["amp envelope"])
    box(ax, 89, 40, 12, 11, "Drive", ["ADAA"])
    box(ax, 104, 36, 27, 19, "Filter (SVF)", ["LP / HP / BP / Notch", "resonance limiter", "follows the amp env.",
                                              "cutoff+env+vel+LFO"], fill="white")
    box(ax, 134, 40, 22, 11, "Pitch-based", ["pan (WIDTH)"])
    arrow(ax, [(93.5, 60), (93.5, 56), (52, 56), (52, 51)])
    arrow(ax, [(34, 46.5), (41, 46.5)])
    arrow(ax, [(34, 36), (37.5, 36), (37.5, 43), (41, 43)])
    arrow(ax, [(63, 45.5), (66, 45.5)])
    arrow(ax, [(84, 45.5), (89, 45.5)])
    arrow(ax, [(101, 45.5), (104, 45.5)])
    arrow(ax, [(131, 45.5), (134, 45.5)])
    # Filter ON crossfades the dry signal with drive + filter together, so they form one stage.
    ax.add_patch(mp.FancyBboxPatch((87, 33.5), 46, 23.5, boxstyle="round,pad=0,rounding_size=1.5",
                                   linewidth=0.7, edgecolor=fs.GREY, facecolor="none", linestyle=(0, (1.5, 1.5))))
    label(ax, 84.5, 31.8, "filter ON / bypass: drive and filter together", ha="right")
    arrow(ax, [(140, 88), (140, 58), (122, 58), (122, 55)], color=MOD, dashed=True)
    label(ax, 141, 62, "LFO cutoff", color=MOD)

    # v1.14.0: the feedback loop. One tap, the filter's output one sample late, feeds three routes
    # (each 0 = off): -> PITCH into the oscillator's phase (Oscillator, Random), -> FOLD into the
    # fold's drive (Oscillator, Random), -> DELAY round a delay of TUNE x the note's period, added
    # after the amp envelope, before the drive (every source).
    tap = (132.5, 45.5)
    ax.add_patch(mp.Circle(tap, 1.0, facecolor=FB, edgecolor=FB, zorder=5))
    arrow(ax, [(tap[0], 46.5), (tap[0], 74.0), (26.0, 74.0), (26.0, 73.0)], color=FB)
    arrow(ax, [(tap[0], 70.0), (98.0, 70.0), (98.0, 68.0)], color=FB)
    label(ax, 112, 75.0, "\u2192 PITCH (phase)", color=FB)
    label(ax, 112, 71.0, "\u2192 FOLD (drive)", color=FB)
    node = (86.5, 45.5)
    ax.add_patch(mp.Circle(node, 1.4, facecolor="white", edgecolor=FB, linewidth=0.8, zorder=5))
    ax.text(node[0], node[1] - 0.1, "+", ha="center", va="center", fontsize=SMALL, color=FB, zorder=6)
    box(ax, 95, 28.4, 30, 4.4, "DELAY \u00d7 TUNE", edge=FB)
    arrow(ax, [(tap[0], 44.5), (tap[0], 30.6), (125, 30.6)], color=FB)
    arrow(ax, [(95, 30.6), (node[0], 30.6), (node[0], 44.1)], color=FB)
    label(ax, 133.6, 53.2, "tap", color=FB)

    # v1.17.3: HEARD (the SHAPE strip's bright line) reads the lowest sounding Oscillator or Random
    # voice after the filter and AT -> AMP, before the pan; the SCOPE and SPECTRUM read the output.
    tap_marker(ax, 134.0, 49.0)
    label(ax, 157.5, 56.4, "HEARD", color=fs.INK, ha="right", weight="bold")
    label(ax, 157.5, 53.6, "(SHAPE strip)", color=fs.INK, ha="right", weight="bold")
    ax.plot([135.0, 142.0], [49.6, 53.0], color=fs.INK, lw=0.5)

    # --- Bottom: the mix ---------------------------------------------------------------------
    box(ax, 2, 10, 14, 11, "Sum", ["all voices"])
    # v1.13.0: CHARACTER, the Volterra stage on the summed voices (skipped at MIX 0).
    box(ax, 18, 10, 19, 11, "CHARACTER", ["Volterra, 3×", "oversampled"], edge=fs.INK)
    box(ax, 39, 10, 14, 11, "Tremolo", ["LFO AMP"], edge=MOD)
    # v1.15.0: the effects on the summed voices, chorus then echo (each skipped at MIX 0).
    box(ax, 55, 10, 15, 11, "Chorus", ["2 moving", "delays; MIX"], edge=FX)
    box(ax, 72, 10, 16, 11, "Echo", ["repeats;", "MIX"], edge=FX)
    box(ax, 90, 10, 13, 11, "Gain", ["GAIN fader"])
    box(ax, 105, 10, 20, 11, "Soft clipper", ["−6 dBFS knee,", "−1 dBFS max"])
    box(ax, 128, 14, 28, 9, "Audio output", ["mono or stereo"], fill=fs.LIGHT)
    box(ax, 128, 2, 29, 9, "Displays", ["scope, spectrum, meters"])
    arrow(ax, [(145, 40), (145, 26.5), (11, 26.5), (11, 21)])
    arrow(ax, [(16, 15.5), (18, 15.5)])
    arrow(ax, [(37, 15.5), (39, 15.5)])
    arrow(ax, [(53, 15.5), (55, 15.5)])
    arrow(ax, [(70, 15.5), (72, 15.5)])
    arrow(ax, [(88, 15.5), (90, 15.5)])
    arrow(ax, [(103, 15.5), (105, 15.5)])
    arrow(ax, [(125, 18.5), (128, 18.5)])
    arrow(ax, [(125, 12.5), (126.5, 12.5), (126.5, 6.5), (128, 6.5)])
    label(ax, 122.5, 4.0, "lock-free FIFO", ha="right")
    tap_marker(ax, 126.5, 12.5)
    label(ax, 124.5, 7.2, "SCOPE, SPECTRUM", color=fs.INK, ha="right", weight="bold")
    arrow(ax, [(158, 95), (159.3, 95), (159.3, 24.5), (46, 24.5), (46, 21)], color=MOD, dashed=True)
    label(ax, 104, 22.8, "tremolo", color=MOD)
    return fig


def main():
    out = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[1] / "images"
    paths = fs.save(draw(), out, "fig10-signal-path")
    print("wrote", paths)


if __name__ == "__main__":
    main()
