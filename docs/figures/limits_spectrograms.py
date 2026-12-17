# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
"""Figure 24: the twelve limits presets (programs 124-135, v1.18.2) as spectrograms.

    python docs/figures/limits_spectrograms.py --vst3 path/to/NeonSynth.vst3 [--out docs/images]

Each panel is one preset, loaded by name and played as its factory-bank row says (the phrases
below), rendered at 48 kHz through the VST3 with the host's 120 BPM, its sequencer on its own
clock (SYNC off). Time runs left to right, pitch bottom to top on a log scale (40 Hz to 8 kHz),
and darker is louder, from each panel's loudest moment down to 70 dB below it (each panel is
scaled on its own). The chance steps of the two sequences come out the same on every render
from a reset, so the figure is the same every time. One label per panel points at what to see.
Writes fig24-limits-spectrograms.svg and .png (300 dpi), and limits-spectrograms.json with the
phrases and each clip's peak. See docs/figures/README.md.
"""
import argparse
import json
import pathlib
import time

import mido
import numpy as np
import pedalboard
from scipy.signal import spectrogram

import figstyle as fs

SR = 48000


def note(n, on, off, velocity=100):
    return [mido.Message("note_on", note=n, velocity=velocity, time=on),
            mido.Message("note_off", note=n, velocity=0, time=off)]


def press(start, length, lo=0, hi=120, steps=32):
    """Channel pressure moving from lo to hi over `length` seconds."""
    return [mido.Message("aftertouch", value=int(lo + (hi - lo) * i / (steps - 1)), time=start + length * i / steps)
            for i in range(steps)]


def chaos_line():
    line = [(60, 0, 2), (63, 1.8, 3), (67, 2.8, 3.6), (70, 3.4, 4.2), (72, 4.0, 7.0), (70, 6.9, 7.6),
            (67, 7.5, 8.2), (63, 8.1, 8.8), (65, 8.7, 12)]
    events = []
    for i, (n, a, b) in enumerate(line):
        events += note(n, a, b, [70, 90, 110, 127][i % 4])
    return events + press(4.5, 2.0) + press(6.6, 0.3, 120, 0) + press(9, 2.5)


def tectonic_line():
    line = [(36, 120), (36, 60), (48, 90), (36, 127), (43, 70), (46, 110), (36, 60), (34, 127)]
    events = []
    for r in range(2):
        for i, (n, v) in enumerate(line):
            t = r * 4 + i * 0.5
            events += note(n, t, t + (0.55 if i in (2, 5) else 0.4), v)
    return events


# (program, name, MIDI events, seconds played, tail seconds, label, (x s, y Hz) of the label's arrow tip)
PANELS = [
    (124, "Event Horizon", note(48, 0, 7.5) + note(45, 8, 15.5) + press(9, 4) + press(13, 2.5, 120, 0), 16, 4),
    (125, "Tuned Cloud Cathedral", note(50, 0, 5.8, 90) + note(45, 6, 11.8, 90), 12, 4),
    (126, "Probability Acid Storm", [], 8, 2),
    (127, "Inharmonic Bell Garden", [], 8, 3),
    (128, "Chaos Fold Lead", chaos_line(), 12.5, 2),
    (129, "Clangor Choir", sum((note(n, i * 4, i * 4 + 3.8, 90) for i, n in enumerate([48, 54, 45, 50])), []), 16, 3),
    (130, "Comb Nebula", note(48, 0, 5, 110) + note(55, 6, 10, 90), 10, 4),
    (131, "Tectonic Sub", tectonic_line(), 8, 1),
    (132, "Harmonic Minor Machine", [], 8, 2),
    (133, "Pressure Beast", note(60, 0, 4.8, 60) + press(0.5, 3.0) + press(3.6, 1.0, 120, 0)
     + note(67, 5, 9.8, 127) + press(5.5, 3.0) + press(8.6, 1.0, 120, 0), 10, 2),
    (134, "Carved Fourier Pulse", [], 6, 2),
    (135, "Total Signal Path", note(48, 0, 4.8, 50) + note(53, 5, 10.8, 127) + press(6, 3) + press(9.5, 1.2, 120, 0), 11, 4),
]

# What to see in each panel: label text, arrow tip (s, Hz), label position (s, Hz).
LABELS = {
    "Event Horizon": ("second chord, key pressed", (10.5, 160), (3.5, 45)),
    "Tuned Cloud Cathedral": ("comb lines: pitch out of the cloud", (3.0, 440), (1.0, 3000)),
    "Probability Acid Storm": ("accent: the fold opens", (4.0, 3500), (0.8, 1100)),
    "Inharmonic Bell Garden": ("partials off the harmonic ladder", (9.0, 1300), (1.0, 3600)),
    "Chaos Fold Lead": ("the melody under the chaos", (5.5, 520), (0.6, 110)),
    "Clangor Choir": ("new key, new sidebands", (4.2, 1700), (1.0, 250)),
    "Comb Nebula": ("the comb rises into tune", (0.7, 420), (2.5, 55)),
    "Tectonic Sub": ("hard note: more harmonics", (1.6, 2500), (2.3, 5000)),
    "Harmonic Minor Machine": ("E major: its G# (208 Hz)", (7.5, 208), (3.0, 3500)),
    "Pressure Beast": ("pressure: vibrato", (3.3, 2500), (5.6, 4200)),
    "Carved Fourier Pulse": ("CHOP and the steps: a grid", (3.0, 280), (2.0, 55)),
    "Total Signal Path": ("hard note, pressed", (7.5, 3000), (5.5, 65)),
}


def load(plugin, name):
    """Chooses a factory preset by name and waits until its parameters have landed."""
    def snapshot():
        return tuple(p.raw_value for p in plugin.parameters.values())

    names = list(plugin.parameters["program"].valid_values)
    other = next(n for n in names[:3] if n not in (name, str(plugin.program)))
    for target in (other, name):
        before = snapshot()
        plugin.program = target
        previous, steady = None, 0
        for _ in range(60):
            time.sleep(0.05)
            now = snapshot()
            steady = steady + 1 if now == previous and now != before else 0
            if steady >= 2:
                break
            previous = now


def render(plugin, name, events, seconds, tail):
    plugin.scale = "Off"   # v1.18.1 host name "Scale": a preset with no scale of its own keeps the one set before
    load(plugin, name)
    assert str(plugin.program) == name and str(plugin.scale) in ("Off", "Whole tone", "Phrygian", "Harmonic minor", "Dorian"), name
    sequenced = bool(plugin.sequencer_on)
    if sequenced:
        plugin.sequencer_sync = False
    a = plugin(events, duration=seconds, sample_rate=SR, num_channels=2, reset=True)
    if sequenced:
        plugin.sequencer_on = False
    b = plugin([], duration=tail, sample_rate=SR, num_channels=2, reset=False)
    audio = np.concatenate([a, b], axis=1).mean(axis=0)
    assert np.all(np.isfinite(audio))
    return audio


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--vst3", required=True)
    ap.add_argument("--out", default=str(pathlib.Path(__file__).resolve().parents[1] / "images"))
    ap.add_argument("--revision", default="unknown")
    args = ap.parse_args()
    out = pathlib.Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    plugin = pedalboard.load_plugin(args.vst3)

    fig = fs.figure(232)
    grid = fig.add_gridspec(4, 3, hspace=0.62, wspace=0.12, left=0.075, right=0.975, top=0.975, bottom=0.05)
    record = dict(revision=args.revision, pedalboard=pedalboard.__version__, sample_rate=SR, panels={})
    for k, (program, name, events, seconds, tail) in enumerate(PANELS):
        x = render(plugin, name, events, seconds, tail)
        f, t, s = spectrogram(x, fs=SR, window="hann", nperseg=4096, noverlap=3584, scaling="spectrum")
        keep = (f >= 40) & (f <= 8000)
        db = 10 * np.log10(np.maximum(s[keep], 1e-20))
        db -= db.max()
        ax = fig.add_subplot(grid[k // 3, k % 3])
        ax.pcolormesh(t, f[keep], db, cmap="Greys", vmin=-70, vmax=0, shading="auto", rasterized=True)
        ax.set_yscale("log")
        ax.set_ylim(40, 8000)
        ax.set_yticks([100, 1000, 8000] if k % 3 == 0 else [])
        ax.set_yticklabels(["100", "1k", "8k"] if k % 3 == 0 else [])
        ax.minorticks_off()
        ax.set_xlim(0, seconds + tail)
        ax.set_title(f"{program}  {name}", loc="left", fontsize=8)
        ax.tick_params(labelsize=7.5)
        if k % 3 == 0:
            ax.set_ylabel("Hz", fontsize=8)
        if k // 3 == 3:
            ax.set_xlabel("seconds", fontsize=8)
        if name in LABELS:
            text, tip, where = LABELS[name]
            ax.annotate(text, xy=tip, xytext=where, fontsize=7, color=fs.AMBER,
                        bbox=dict(boxstyle="round,pad=0.2", fc="white", ec=fs.AMBER, lw=0.5),
                        arrowprops=dict(arrowstyle="->", color=fs.AMBER, lw=0.8))
        record["panels"][name] = dict(program=program, seconds=seconds, tail=tail,
                                      peak_dbfs=round(float(20 * np.log10(np.abs(x).max())), 1),
                                      notes=[(m.note, round(m.time, 3), m.velocity) for m in events if m.type == "note_on"])
        print(name, record["panels"][name]["peak_dbfs"], flush=True)
    _, png = fs.save(fig, out, "fig24-limits-spectrograms")
    # Twelve 300 dpi spectrograms make a large PNG: 128 colours (greys and the amber) bring it to about 1 MB.
    from PIL import Image
    Image.open(png).convert("RGB").quantize(128, dither=Image.Dither.NONE).save(png, optimize=True)
    (out / "limits-spectrograms.json").write_text(json.dumps(record, indent=2) + "\n")


if __name__ == "__main__":
    main()
