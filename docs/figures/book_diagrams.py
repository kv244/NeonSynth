# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""The companion book's drawn diagrams after Figure 1.1 (v1.18.2): they replace the text
diagrams of Chapters 13 and 15, in Figure 1.1's house style (dsp_architecture.py's boxes and
arrows, figstyle.py's colours). Drawn from the source, not from audio:

- Figure 13.1, the feedback loop (Feedback.h FeedbackStage, NeonSynthVoice.h renderSamples()):
  one tap w[n] after the filter, read one sample later by -> PITCH (the oscillator's phase,
  with FM's; Oscillator and Random), -> FOLD (DRIVE x (1 + a_F S(w)); Oscillator and Random)
  and -> DELAY (a delay line of period x TUNE, Hermite tap, into the + after the amp envelope;
  every source). Each route shapes the tap with S(w) = tanh(w / 0.25) and a 10 Hz DC blocker,
  and scales it by its amount (10 ms glide), FEEDBACK VEL at note-on and LFO FEEDBACK per sample
  (FeedbackStage::beginSample). After the tap: the output DC blocker (only while -> PITCH or
  -> FOLD runs, blockOutputDc), AT -> AMP, the HEARD tap, the pan.
- Figure 15.1, the output stage (NeonSynthProcessor processBlock(), renderOutputStage()):
  sum -> CHARACTER -> tremolo -> chorus -> echo -> reverb -> GAIN -> soft clipper, each effect
  skipped while its MIX is 0, with each effect's mix law as its process() computes it
  (Chorus.h crossfades, Echo.h and Reverb.h add to the full dry signal).
- Figure 15.2, the echo's loop on one side (Echo.h process()): in -> + -> delay line ->
  Hermite tap -> TONE low-pass -> soft clip -> wet, x FEEDBACK back to the +; out = in + M_e wet.

Run from the repository root:

    python3 docs/figures/book_diagrams.py [out_dir]     (default docs/theory/images)

Writes feedback-loop, output-stage and echo-loop (.svg and .png).
"""
import sys
from pathlib import Path

import matplotlib.patches as mp

sys.path.insert(0, str(Path(__file__).resolve().parent))
import figstyle as fs  # noqa: E402
from dsp_architecture import FB, FX, MOD, SMALL, VEL, arrow, box, label, tap_marker  # noqa: E402


def canvas(height):
    fig = fs.figure(height)
    ax = fig.add_axes([0, 0, 1, 1])
    ax.set_xlim(0, fs.WIDTH_MM)
    ax.set_ylim(0, height)
    ax.axis("off")
    return fig, ax


def node(ax, x, y, color=fs.INK):
    """A summing node: a small circle with a +."""
    ax.add_patch(mp.Circle((x, y), 1.5, facecolor="white", edgecolor=color, linewidth=0.8, zorder=5))
    ax.text(x, y - 0.1, "+", ha="center", va="center", fontsize=SMALL, color=color, zorder=6)


def feedback_loop():
    """Figure 13.1: the voice's chain, its tap and the three routes back into it."""
    height = 100.0
    fig, ax = canvas(height)
    y1, h1 = 64, 13
    m1 = y1 + h1 / 2
    box(ax, 2, y1, 21, h1, "Source", ["Osc., Random,", "Sample, Granular"])
    box(ax, 27, y1, 16, h1, "CHOP")
    box(ax, 47, y1, 16, h1, "Noise")
    box(ax, 67, y1, 18, h1, "Fold", ["DRIVE"])
    box(ax, 89, y1, 18, h1, "Ring")
    box(ax, 111, y1, 22, h1, "Amp", ["level ×", "amp env."], edge=VEL)
    for a, b in [(23, 27), (43, 47), (63, 67), (85, 89), (107, 111)]:
        arrow(ax, [(a, m1), (b, m1)])
    label(ax, 27, y1 - 2.8, "CHOP, Noise, Fold: Oscillator and Random only", style="italic")
    sum_node = (139, m1)
    node(ax, *sum_node, color=FB)
    arrow(ax, [(133, m1), (sum_node[0] - 1.5, m1)])
    box(ax, 145, y1, 13, h1, "Drive", ["ADAA"])
    arrow(ax, [(sum_node[0] + 1.5, m1), (145, m1)])

    # Row 2, right to left: the filter, the tap, the output DC blocker, AT -> AMP, the pan.
    y2, h2 = 38, 13
    m2 = y2 + h2 / 2
    box(ax, 143, y2, 15, h2, "Filter", ["SVF"])
    arrow(ax, [(151.5, y1), (151.5, y2 + h2)])
    tap = (129, m2)
    box(ax, 95, y2, 27, h2, "Output DC block", ["10 Hz, only while", "→ PITCH or → FOLD runs"], size=SMALL + 0.5)
    box(ax, 66, y2, 23, h2, "× AT → AMP", ["the routes never", "hear it"], edge=MOD)
    box(ax, 36, y2, 20, h2, "Pan", ["by pitch"])
    arrow(ax, [(143, m2), (122, m2)])
    arrow(ax, [(95, m2), (89, m2)])
    arrow(ax, [(66, m2), (56, m2)])
    tap_marker(ax, 61, m2)
    label(ax, 61, y2 - 2.6, "HEARD", color=fs.INK, ha="center", weight="bold")
    arrow(ax, [(36, m2), (28, m2)])
    label(ax, 27, m2, "to the sum of the voices", color=fs.INK, ha="right")

    # The three routes, read one sample later.
    top = 90
    arrow(ax, [tap, (tap[0], 57.5), (159.5, 57.5), (159.5, top), (12.5, top), (12.5, y1 + h1)], color=FB, over=True)
    arrow(ax, [(76, top), (76, y1 + h1)], color=FB)
    label(ax, 14, top + 2.4, "→ PITCH: an offset to the phase the wave is read at (with FM's)", color=FB)
    label(ax, 77.5, 83.2, "→ FOLD: DRIVE × (1 + a·S(w))", color=FB)
    box(ax, 100, 17, 32, 11, "→ DELAY", ["delay line, period × TUNE,", "Hermite tap; every source"],
        edge=FB, size=SMALL + 0.5)
    arrow(ax, [tap, (tap[0], 28)], color=FB)
    arrow(ax, [(132, 22.5), (139, 22.5), (sum_node[0], sum_node[1] - 1.5)], color=FB, over=True)
    ax.add_patch(mp.Circle(tap, 1.0, facecolor=FB, edgecolor=FB, zorder=7))
    label(ax, 126, 54.6, "tap w[n], read one sample later", color=FB, ha="right")

    # How each route treats the tap.
    label(ax, 2, 12.5, "Each route:", color=fs.INK, weight="bold")
    label(ax, 2, 8.2, r"$S(w) = \tanh(w/0.25)$ → 10 Hz DC blocker → × its amount (10 ms glide)", color=fs.INK)
    label(ax, 2, 3.9, r"× $\max(0,\ 1 + \mathrm{FEEDBACK\ VEL}\cdot v)$ at note-on"
                      r"   × $\max(0,\ 1 + \mathrm{LFO\ FEEDBACK}\cdot m[n])$ each sample", color=fs.INK)
    return fig, height


def output_stage():
    """Figure 15.1: the summed voices to the output, with each effect's mix law."""
    height = 72.0
    fig, ax = canvas(height)
    y1, h1 = 50, 14
    m1 = y1 + h1 / 2
    box(ax, 2, y1, 18, h1, "Σ", ["the voices"])
    box(ax, 25, y1, 30, h1, "CHARACTER", ["Volterra, 3×", "oversampled; MIX"])
    box(ax, 60, y1, 22, h1, "Tremolo", ["× tr[n]"], edge=MOD)
    box(ax, 87, y1, 32, h1, "Chorus", ["2 copies, 15 ms ± DEPTH,", "in quadrature"], edge=FX)
    box(ax, 124, y1, 34, h1, "Echo", ["loop of T (a division", "or TIME), TONE, clip"], edge=FX)
    for a, b in [(20, 25), (55, 60), (82, 87), (119, 124)]:
        arrow(ax, [(a, m1), (b, m1)])
    y2, h2 = 20, 14
    m2 = y2 + h2 / 2
    box(ax, 120, y2, 38, h2, "Reverb", ["8-line FDN (§15.9)"], edge=FX)
    box(ax, 92, y2, 20, h2, "GAIN", ["fader"])
    box(ax, 60, y2, 24, h2, "Soft clipper", ["−6 dBFS knee,", "−1 dBFS max"])
    box(ax, 30, y2 + 2, 22, 10, "Audio out", ["stereo or mono"], fill=fs.LIGHT)
    arrow(ax, [(153, y1), (153, y2 + h2)])
    for a, b in [(120, 112), (92, 84), (60, 52)]:
        arrow(ax, [(a, m2), (b, m2)])
    # The mix laws, under each effect.
    label(ax, 103, y1 - 2.8, r"out = dry + $M_c$(copy − dry)", color=FX, ha="center")
    label(ax, 141, y1 - 2.8, r"out = in + $M_e\cdot$wet", color=FX, ha="center")
    label(ax, 139, y2 - 2.8, r"out = dry + $M_v\cdot$room", color=FX, ha="center")
    label(ax, 2, 8, "Each effect is skipped while its MIX is 0; the chorus crossfades, the echo and the reverb add"
          " to the full dry sound.", color=FX)
    label(ax, 2, 3.5, "On a mono bus the effects run on a stereo copy, and the bus gets the mean of the two sides.",
          color=fs.GREY)
    tap_marker(ax, 56, m2)
    label(ax, 56, y2 - 2.6, "SCOPE", color=fs.INK, ha="center", weight="bold")
    return fig, height


def echo_loop():
    """Figure 15.2: the echo's feedback comb, one side."""
    height = 40.0
    fig, ax = canvas(height)
    y, h = 18, 11
    m = y + h / 2
    label(ax, 2, m, "in", color=fs.INK, weight="bold")
    node(ax, 14, m)
    box(ax, 20, y, 24, h, "Delay line", ["T at the tempo", "or TIME"])
    box(ax, 48, y, 22, h, "Hermite tap", ["4 points"])
    box(ax, 74, y, 22, h, "TONE", ["low-pass"])
    box(ax, 100, y, 22, h, "Soft clip", ["knee −6 dBFS"])
    arrow(ax, [(6, m), (12.5, m)])
    arrow(ax, [(15.5, m), (20, m)])
    for a, b in [(44, 48), (70, 74), (96, 100)]:
        arrow(ax, [(a, m), (b, m)])
    out_node = (148, m)
    arrow(ax, [(122, m), (132, m)])
    box(ax, 132, y + 2, 10, h - 4, "× $M_e$", edge=FX, size=SMALL + 0.5)
    arrow(ax, [(142, m), (out_node[0] - 1.5, m)])
    node(ax, *out_node)
    label(ax, 152, m, "out", color=fs.INK, weight="bold")
    label(ax, 126.5, m + 2.6, "wet", color=fs.INK, ha="center")
    # The loop back through FEEDBACK, and the dry path at its own level.
    arrow(ax, [(127, m), (127, 7), (80, 7)], color=FB)
    box(ax, 60, 3, 20, 8, "× FEEDBACK", ["0 to 95%"], edge=FB, size=SMALL + 0.5)
    arrow(ax, [(60, 7), (14, 7), (14, m - 1.5)], color=FB)
    arrow(ax, [(9, m), (9, 36), (out_node[0], 36), (out_node[0], m + 1.5)])
    label(ax, 78, 38, "the dry signal, at its own level whatever MIX is:  out = in + $M_e\\cdot$wet",
          color=fs.INK, ha="center")
    return fig, height


def size_in_mm(svg, height):
    """As in dsp_architecture.py: the SVG's size in millimetres, so it prints 160 mm wide."""
    text = svg.read_text(encoding="utf-8")
    text = text.replace(f'width="{fs.WIDTH_MM / 25.4 * 72:f}pt"', f'width="{fs.WIDTH_MM:g}mm"', 1)
    text = text.replace(f'height="{height / 25.4 * 72:f}pt"', f'height="{height:g}mm"', 1)
    if f'width="{fs.WIDTH_MM:g}mm"' not in text or f'height="{height:g}mm"' not in text:
        raise SystemExit(f"{svg}: the size matplotlib wrote was not found; check size_in_mm()")
    svg.write_text(text, encoding="utf-8")


def main():
    out = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[1] / "theory" / "images"
    out.mkdir(parents=True, exist_ok=True)
    for name, draw in [("feedback-loop", feedback_loop), ("output-stage", output_stage), ("echo-loop", echo_loop)]:
        fig, height = draw()
        svg, png = fs.save(fig, out, name)
        size_in_mm(svg, height)
        print("wrote", svg, png)


if __name__ == "__main__":
    main()
