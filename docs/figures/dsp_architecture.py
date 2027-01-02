# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""The book's Figure 1.1: the DSP architecture and signal flow (explanatory schematic, v1.18.3).

The companion book's counterpart of the manual's Figures 10 and 20 (signal_flow.py,
signal_overview.py), in the same house style, with the whole path on one portrait page: the
notes in, the shared modulation, one voice with its feedback loop, and the output stage.
Drawn from the source, not from audio. It is also the picture under "How the sound is made" in
the README. At every release, compare each box and arrow with the code named below, redraw what
changed (with the README's alt text and the book's alt text and caption), and only then change the
version in the next line: tests/integrity.py fails until it names the release.

Checked against the v1.18.3 source:

- notes in: MidiRouter (keyboard on channel 1 with HOLD and CHORD, a chord with a note outside
  SCALE kept silent (Harmony::fits), the sequencer on channel 16, whose steps play the held keys
  with ARP on (ArpSource, Arpeggiator.h),
  its CHANCE drawn from a xorshift64 generator in StepSequencer.h), then PlayingSynthesiser and
  VoiceAllocator (the first VOICES of NeonSynthProcessor::numVoices = 16; LEGATO and slides move
  a sounding voice);
- shared modulation, Modulation::render(), once per block: r[n] = 2^((bend + vibrato + LFO
  pitch) / 12), the wheel's vibrato at vibratoRateHz = 5.5, the LFO's five shapes (Lfo::Shape),
  the LFO cutoff, the tremolo (applyAmplitude) and LFO -> FEEDBACK;
- one voice, NeonSynthVoice::renderSamples() and nextRingFmSourceSample(): the pitch ratio
  pitchRatioAt() = r[n] x AT vibrato x 2^o[n] (GLIDE) x 2^(p[n]/12) (pitch envelope) for all four
  sources; Oscillator and Random with CHOP inside the oscillator (Oscillator.h), then Sculpt
  (noise, then the sine fold, 2x oversampled); the ring (1 - M) x + M x c[n] on every source; velocity
  level x amp envelope; the + of the -> DELAY return; drive (ADAA) and the SVF, crossfaded together
  by filter ON; the feedback tap (FeedbackStage::push); the output DC blocker, only while
  -> PITCH or -> FOLD runs (blockOutputDc); AT -> AMP; the HEARD tap (the SHAPE strip and SLOW);
  the pitch-based pan, which PAN SPREAD's stereo grains replace with their own (StereoCloud.h);
- the output stage, processBlock() and renderOutputStage(): CHARACTER (Volterra.h), the
  tremolo, chorus -> echo -> reverb (each skipped at MIX 0), GAIN, the soft clipper, A/B
  compare's loudness match (AbSnapshots::getTrimGain(), 0 dB or below), then the scope FIFO
  (pushScope) and, in the Standalone, the Recorder.

Run from the repository root:

    python3 docs/figures/dsp_architecture.py [out_dir]     (default docs/theory/images)

Writes dsp-architecture.svg and .png in the house style (figstyle.py).
"""
import sys
from pathlib import Path

import matplotlib.patches as mp
import matplotlib.patheffects as pe

sys.path.insert(0, str(Path(__file__).resolve().parent))
import figstyle as fs  # noqa: E402

W, H = 160.0, 193.0          # mm; the axes use millimetres as data units
SMALL, BODY = 6.0, 7.0       # pt, as figures 10 and 20
FB = "#c8442a"               # the feedback routes (as in figures 10 and 20)
FX = "#6a46c8"               # the effects (as in figures 10 and 20)
MOD = fs.ACCENT              # shared modulation and aftertouch
VEL = fs.AMBER               # velocity and the envelopes
HALO = [pe.Stroke(linewidth=2.6, foreground="white"), pe.Normal()]   # a line drawn over another


def box(ax, x, y, w, h, title, lines=(), edge=fs.INK, fill="white", size=BODY):
    ax.add_patch(mp.FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0,rounding_size=1.2",
                                   linewidth=0.8, edgecolor=edge, facecolor=fill, zorder=3))
    top = y + h / 2 + (len(lines) * 2.6) / 2
    ax.text(x + w / 2, top, title, ha="center", va="center", fontsize=size, fontweight="bold", color=fs.INK,
            zorder=4)
    for i, line in enumerate(lines):
        ax.text(x + w / 2, top - 2.9 * (i + 1), line, ha="center", va="center", fontsize=SMALL, color=fs.INK,
                zorder=4)


def arrow(ax, pts, color=fs.INK, dashed=False, over=False):
    """A polyline through pts with an arrowhead at the end; over: drawn with a white halo."""
    xs, ys = zip(*pts)
    ls = (0, (2.5, 1.5)) if dashed else "-"
    effects = HALO if over else None
    ax.plot(xs, ys, color=color, lw=0.8, linestyle=ls, solid_capstyle="butt", path_effects=effects,
            zorder=5 if over else 2)
    ax.annotate("", xy=pts[-1], xytext=pts[-2], zorder=6,
                arrowprops=dict(arrowstyle="-|>,head_length=0.55,head_width=0.3", mutation_scale=8, color=color,
                                lw=0.8, linestyle="-", shrinkA=0, shrinkB=0))


def label(ax, x, y, text, color=fs.GREY, ha="left", style="normal", weight="normal", size=SMALL):
    ax.text(x, y, text, ha=ha, va="center", fontsize=size, color=color, style=style, fontweight=weight, zorder=7)


def tap_marker(ax, x, y):
    """A small black diamond: where a display reads the sound (as in figures 10 and 20)."""
    ax.add_patch(mp.RegularPolygon((x, y), 4, radius=1.3, orientation=0, facecolor=fs.INK,
                                   edgecolor="white", linewidth=0.4, zorder=8))


def region(ax, x, y, w, h, title):
    ax.add_patch(mp.FancyBboxPatch((x, y), w, h, boxstyle="round,pad=0,rounding_size=2", linewidth=0.8,
                                   edgecolor=fs.GREY, facecolor="none", linestyle=(0, (4, 2)), zorder=1))
    label(ax, x + 2, y + h - 2.6, title, color=fs.INK, weight="bold", size=BODY)


def notes_and_modulation(ax):
    """Top: the notes in, voice allocation and the modulation worked out once per block."""
    box(ax, 2, 181, 33, 10, "Keyboard MIDI", ["ch. 1: velocity, pressure"])
    box(ax, 2, 167, 33, 12, "Step sequencer", ["16 steps, ch. 16: TIE,", "SLIDE, CHANCE (xorshift64)"])
    box(ax, 39, 167, 31, 24, "MIDI routing", ["HOLD (keyboard)", "CHORD (keys; steps", "with CHORD STEPS),",
                                              "silent if out of SCALE", "ARP: steps play keys",
                                              "sequencer mode"])
    box(ax, 74, 167, 30, 24, "Voice allocation", ["first N of 16 voices", "(VOICES; 1 = mono)", "LEGATO, slides:",
                                                  "move a sounding voice"])
    arrow(ax, [(35, 186), (37, 186), (37, 182), (39, 182)])
    arrow(ax, [(35, 173), (37, 173), (37, 176), (39, 176)])
    arrow(ax, [(70, 179), (74, 179)])
    box(ax, 108, 166, 50, 25, "Shared modulation, per block", ["pitch bend; mod-wheel vibrato 5.5 Hz",
                                                               "LFO: sine, tri, square, saw, random",
                                                               r"$r[n] = 2^{(\mathrm{bend}+\mathrm{vib}+\mathrm{LFO})/12}$",
                                                               "LFO cutoff · tremolo tr[n] · LFO → FB"],
        edge=MOD)


def voice(ax):
    """Middle: one voice, its sources, its chain and its feedback loop."""
    region(ax, 2, 52, 155, 113, "One voice (16 in all; one source per note)")
    arrow(ax, [(89, 167), (89, 165)])
    label(ax, 87.5, 163.2, "note, velocity, pressure", color=fs.INK, ha="right")

    # The voice's pitch, read by all four sources, and how velocity reaches the voice.
    box(ax, 4, 149, 98, 10, "Voice pitch", [r"$r[n] \cdot \mathrm{AT\ vib.}[n] \cdot 2^{o[n]}\,(\mathrm{GLIDE})"
                                            r" \cdot 2^{p[n]/12}\,(\mathrm{pitch\ env.})$"], edge=MOD)
    arrow(ax, [(110, 166), (110, 154), (102, 154)], color=MOD, dashed=True)
    arrow(ax, [(12, 149), (12, 140)], color=MOD, dashed=True)
    label(ax, 13.2, 146.6, "every source reads at note × pitch", color=MOD)
    box(ax, 114, 149, 41, 10, "Velocity", ["level, cutoff, FM index, fold", "drive, pitch env., feedback"],
        edge=VEL)

    # The four sources.
    box(ax, 5, 124, 32, 16, "Oscillator", ["sine, square, tri, saw", "BLEP, CUSTOM or NAIVE", "phase: FM, → PITCH"])
    box(ax, 5, 109, 32, 12, "Random", ["16 steps, evolving", "phase: FM, → PITCH"])
    box(ax, 5, 94, 32, 12, "Sample", ["Catmull-Rom; full,", "½- and ¼-rate copies"])
    box(ax, 5, 80, 32, 11, "Granular", ["up to 32 grains; own", "pans with PAN SPREAD"])

    # CHOP (inside the oscillators), noise, fold: Oscillator and Random only.
    label(ax, 46, 138.6, "Oscillator and Random only", style="italic")
    box(ax, 46, 124, 22, 12, "CHOP", ["16 × COMB steps", "(in the osc.)"])
    box(ax, 72, 124, 20, 12, "Noise", ["equal-power"])
    box(ax, 96, 124, 24, 12, "Fold", ["sine, 2×", "oversampled"])
    arrow(ax, [(37, 132), (41, 132), (41, 130), (46, 130)])
    ax.plot([37, 41, 41], [115, 115, 130], color=fs.INK, lw=0.8, zorder=2)
    arrow(ax, [(68, 130), (72, 130)])
    arrow(ax, [(92, 130), (96, 130)])

    # The chain: ring, amp, the comb's +, drive and filter, the tap.
    y, h = 92, 14
    mid = y + h / 2
    box(ax, 44, y, 23, h, "Ring", [r"$(1-M)\,x + M\,x\,c[n]$", "every source"])
    arrow(ax, [(108, 124), (108, 113), (55.5, 113), (55.5, y + h)])
    arrow(ax, [(37, 100), (44, 100)])
    arrow(ax, [(37, 85.5), (41, 85.5), (41, 96), (44, 96)])
    box(ax, 46, 74, 30, 11, "Sine carrier c[n]", ["RATIO × pitch, or HZ;", "also FM's phase offset"])
    arrow(ax, [(55.5, 85), (55.5, y)])
    box(ax, 70, y, 19, h, "Amp", ["velocity ×", "amp ADSR"], edge=VEL)
    node = (92.5, mid)
    box(ax, 96, y, 14, h, "Drive", ["ADAA"])
    box(ax, 113, 88, 28, 22, "Filter (SVF)", ["LP · HP · BP · Notch", "van der Pol limit,", "ceiling = vel. × env.",
                                              "cutoff: env, vel, LFO, AT"])
    arrow(ax, [(67, mid), (70, mid)])
    arrow(ax, [(89, mid), (node[0] - 1.4, mid)])
    arrow(ax, [(node[0] + 1.4, mid), (96, mid)])
    arrow(ax, [(110, mid), (113, mid)])
    ax.add_patch(mp.FancyBboxPatch((94, 86.5), 49, 25, boxstyle="round,pad=0,rounding_size=1.5", linewidth=0.7,
                                   edgecolor=fs.GREY, facecolor="none", linestyle=(0, (1.5, 1.5)), zorder=2))
    label(ax, 142.5, 114.2, "filter ON: one stage", ha="right")

    # The feedback loop: one tap, the filter's output, read one sample later by three routes.
    tap = (146, mid)
    ax.plot([141, 151, 151], [mid, mid, 70], color=fs.INK, lw=0.8, zorder=2)
    arrow(ax, [(151, 71), (151, 70)])
    arrow(ax, [(tap[0], mid), (tap[0], 145), (28, 145), (28, 140)], color=FB, over=True)
    arrow(ax, [(tap[0], 142), (108, 142), (108, 136)], color=FB, over=True)
    label(ax, 60, 146.6, "→ PITCH: phase offset, with FM's", color=FB)
    label(ax, 111, 140.4, "→ FOLD: × fold drive", color=FB)
    ax.add_patch(mp.Circle(node, 1.4, facecolor="white", edgecolor=FB, linewidth=0.8, zorder=5))
    ax.text(node[0], node[1] - 0.1, "+", ha="center", va="center", fontsize=SMALL, color=FB, zorder=6)
    box(ax, 99, 79, 32, 8, "→ DELAY", ["period × TUNE, Hermite"], edge=FB, size=SMALL)
    arrow(ax, [(tap[0], mid), (tap[0], 83), (131, 83)], color=FB)
    arrow(ax, [(99, 83), (node[0], 83), (node[0], mid - 1.4)], color=FB)
    ax.add_patch(mp.Circle(tap, 1.0, facecolor=FB, edgecolor=FB, zorder=7))
    label(ax, 147.6, 102.5, "tap w[n]", color=FB)

    # After the tap: DC blocker, AT -> AMP, HEARD, pan (right to left).
    yc, hc = 58, 12
    midc = yc + hc / 2
    box(ax, 131, yc, 25, hc, "Output DC block", ["10 Hz, while → PITCH", "or → FOLD runs"])
    box(ax, 104, yc, 23, hc, "× AT → AMP", ["pressure swell"], edge=MOD)
    box(ax, 66, yc, 28, hc, "Pitch-based pan", ["C4 centre; WIDTH"])
    arrow(ax, [(131, midc), (127, midc)])
    arrow(ax, [(104, midc), (94, midc)])
    tap_marker(ax, 99, midc)
    label(ax, 99, 55.0, "HEARD (SHAPE strip, SLOW)", color=fs.INK, ha="center", weight="bold")


def output(ax):
    """Bottom: the summed voices, CHARACTER, the tremolo, the effects, GAIN and the clipper."""
    yd, hd = 31, 14
    midd = yd + hd / 2
    arrow(ax, [(66, 64), (9, 64), (9, yd + hd)])
    label(ax, 12, 49.2, "All voices together, per block", color=fs.INK, weight="bold", size=BODY)
    box(ax, 3, yd, 14, hd, "Σ", ["voices"])
    box(ax, 21, yd, 37, hd, "CHARACTER", ["Volterra, 64-tap kernels;", "3× between 181-tap", "Kaiser FIRs; MIX"])
    box(ax, 62, yd, 18, hd, "Tremolo", ["× tr[n]"], edge=MOD)
    box(ax, 85, yd, 22, hd, "Chorus", ["2 delays swept", "in quadrature"], edge=FX)
    box(ax, 110, yd, 20, hd, "Echo", ["TONE, ping-", "pong, SYNC"], edge=FX)
    box(ax, 133, yd, 23, hd, "Reverb", ["8-line FDN", "(Hadamard)"], edge=FX)
    for a, b in [(17, 21), (58, 62), (80, 85), (107, 110), (130, 133)]:
        arrow(ax, [(a, midd), (b, midd)])
    ax.add_patch(mp.FancyBboxPatch((83, 29), 75, 18, boxstyle="round,pad=0,rounding_size=1.5", linewidth=0.7,
                                   edgecolor=FX, facecolor="none", linestyle=(0, (1.5, 1.5)), zorder=2))
    label(ax, 144, 25.6, "each effect skipped at MIX 0", color=FX, ha="right")
    # the tremolo's gain comes from the shared modulation
    arrow(ax, [(158, 172), (159.4, 172), (159.4, 48.5), (71, 48.5), (71, yd + hd)], color=MOD, dashed=True)
    label(ax, 74, 50.3, "tremolo tr[n]", color=MOD)

    # GAIN, the clipper, A/B's loudness match, the output and the displays (right to left).
    ye, he = 8, 13
    mide = ye + he / 2
    box(ax, 138, ye, 18, he, "GAIN", ["fader"])
    box(ax, 111, ye, 23, he, "Soft clipper", ["−6 dBFS knee,", "−1 dBFS max"])
    box(ax, 85, ye, 22, he, "A/B match", ["evens loudness,", "0 dB or less"])
    box(ax, 52, ye + 2, 24, 9, "Audio out", ["stereo or mono"], fill=fs.LIGHT)
    box(ax, 72 - 41, 0.6, 37, 8.2, "Displays, REC", ["scope, spectrum, meters"])
    arrow(ax, [(146, yd), (146, ye + he)])
    arrow(ax, [(138, mide), (134, mide)])
    arrow(ax, [(111, mide), (107, mide)])
    arrow(ax, [(85, mide), (76, mide)])
    arrow(ax, [(80.5, mide), (80.5, 4.7), (68, 4.7)])
    tap_marker(ax, 80.5, mide)
    label(ax, 82.5, 4.6, "SCOPE, SPECTRUM (FIFO); REC in the Standalone", color=fs.INK, weight="bold")

    # Legend.
    for i, (text, color, dashed) in enumerate([("audio", fs.INK, False), ("modulation", MOD, True),
                                               ("feedback, next sample", FB, False)]):
        yy = 22.5 - 4.2 * i
        ax.plot([3, 9], [yy, yy], color=color, lw=0.8, linestyle=(0, (2.5, 1.5)) if dashed else "-")
        label(ax, 10.5, yy, text, color=fs.INK)
    ax.add_patch(mp.Rectangle((3, 9.4), 6, 2.2, facecolor="white", edgecolor=FX, linewidth=0.8))
    label(ax, 10.5, 10.5, "effects", color=fs.INK)
    tap_marker(ax, 6, 5.5)
    label(ax, 10.5, 5.5, "a display reads", color=fs.INK)


def draw():
    fig = fs.figure(H)
    ax = fig.add_axes([0, 0, 1, 1])
    ax.set_xlim(0, W)
    ax.set_ylim(0, H)
    ax.axis("off")
    notes_and_modulation(ax)
    voice(ax)
    output(ax)
    return fig


def size_in_mm(svg):
    """Gives the SVG its size in millimetres. Matplotlib writes points, which the book's printer
    (Chromium) reads as CSS pixels, so the figure printed at 72/96 of its width (116 mm, not 160)."""
    text = svg.read_text(encoding="utf-8")
    text = text.replace(f'width="{fs.WIDTH_MM / 25.4 * 72:f}pt"', f'width="{fs.WIDTH_MM:g}mm"', 1)
    text = text.replace(f'height="{H / 25.4 * 72:f}pt"', f'height="{H:g}mm"', 1)
    if f'width="{fs.WIDTH_MM:g}mm"' not in text or f'height="{H:g}mm"' not in text:
        raise SystemExit(f"{svg}: the size matplotlib wrote was not found; check size_in_mm()")
    svg.write_text(text, encoding="utf-8")


def main():
    out = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parents[1] / "theory" / "images"
    svg, png = fs.save(draw(), out, "dsp-architecture")
    size_in_mm(svg)
    print("wrote", (svg, png))


if __name__ == "__main__":
    main()
