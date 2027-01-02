# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""
What only grains can do: five recordings, each played by the Sample source and then by the
Granular source (v1.18.4). The Sample source ties speed to pitch and can only run through a file;
the grain cloud sets pitch (the key), speed (SCAN), place (POS) and order (SPRAY) separately.

    python docs/demo/granular_demo.py path/to/NeonSynth.vst3 [out.wav] [--preview]

The recordings come from grain_sources.py, made afresh from the same plug-in; they are also in
demos/samples/grains/, to LOAD. --preview renders the first recording only. The WAV is followed by a
cue list (same name, .txt). The parts are set to equal loudness (RMS), so none wins by being louder.
Needs the Python test requirements (numpy, mido, pedalboard).
"""
import sys
import tempfile
from pathlib import Path

import numpy as np
import pedalboard

from grain_sources import SR, write_all
from render_presets import note, plugin_path
from ringtone import render, write

GAP = 0.7
TAIL = 0.6

COMMON = {"filter_enabled": False, "attack": 0.005, "decay": 0.1, "sustain": 1.0, "release": 0.25,
          "stereo_width": 0.3, "amp_velocity": 0.0}
SAMPLE = {**COMMON, "source": "Sample", "sample_loop": "One-shot"}
GRAIN = {**COMMON, "source": "Granular", "attack": 0.02, "grain_pitch_jitter": 0.0, "grain_pan_spread": 40.0}


def keys(*notes: int, start: float = 0.0, end: float = 1.0) -> list:
    return [m for n in notes for m in note(n, start, end)]


def spray_opens(t: float) -> dict:
    """SPRAY: 2% for 1.5 s, up to 100% by 6.5 s, then held."""
    return {"grain_spray": float(np.clip((t - 1.5) / 5.0, 0.02, 1.0))}


def ladder_tone(t: float) -> dict:
    """POS: up the ladder and down again over 8 s, as a hand on a tone knob would."""
    return {"grain_position": float(0.03 + 0.9 * np.sin(np.pi * min(t, 8.0) / 8.0))}


TUNE = [(48, 0), (55, 1), (60, 2), (58, 3), (55, 4), (53, 5), (51, 6), (48, 7)]

# file: [(cue, parameters, notes, seconds the notes last, automation or None)]
PARTS = {
    "talking-machine-C3": [
        ("Sample: said once, then an octave down. Lower is also slower", {**SAMPLE, "sample_root": 48},
         keys(48, end=1.9) + keys(36, start=2.2, end=6.0), 6.0, None),
        ("Granular: five times slower on the same note (SCAN +0.20x)",
         {**GRAIN, "sample_root": 48, "grain_position": 0.0, "grain_scan": 0.2, "grain_size": 70.0, "grain_density": 70.0,
          "grain_spray": 0.01}, keys(48, end=9.2), 9.2, None),
        ("Granular: stopped inside the \"o\", and played as a chord (POS 30%, SCAN 0)",
         {**GRAIN, "sample_root": 48, "grain_position": 0.3, "grain_scan": 0.0, "grain_size": 90.0, "grain_density": 60.0,
          "grain_spray": 0.03, "attack": 0.2}, keys(48, 51, 55, 60, end=4.0), 4.0, None)],
    "drum-bar-120-C4": [
        ("Sample: a C major triad. Three pitches, three tempos", {**SAMPLE, "sample_loop": "Loop", "sample_root": 60},
         keys(60, 64, 67, end=4.0), 4.0, None),
        ("Granular: the same triad, one tempo (SCAN +1.00x, 120 BPM)",
         {**GRAIN, "sample_root": 60, "grain_position": 0.0, "grain_scan": 1.0, "grain_size": 35.0, "grain_density": 120.0,
          "grain_spray": 0.0},
         keys(60, 64, 67, end=4.0), 4.0, None),
        ("Granular: the same again at 80 BPM, the pitches unmoved (SCAN +0.67x)",
         {**GRAIN, "sample_root": 60, "grain_position": 0.0, "grain_scan": 0.67, "grain_size": 35.0, "grain_density": 120.0,
          "grain_spray": 0.0},
         keys(60, 64, 67, end=6.0), 6.0, None)],
    "rising-notes-C4": [
        ("Sample: eight notes, one after another", {**SAMPLE, "sample_root": 60}, keys(60, end=4.0), 4.0, None),
        ("Granular: one key held while SPRAY opens from 2% to 100%. The tune becomes its own chord",
         {**GRAIN, "sample_root": 60, "grain_position": 0.44, "grain_scan": 0.0, "grain_size": 220.0, "grain_density": 45.0},
         keys(60, end=9.0), 9.0, spray_opens)],
    "struck-bell-C4": [
        ("Sample: one stroke, and it dies away", {**SAMPLE, "sample_root": 60}, keys(60, end=4.0), 4.0, None),
        ("Granular: the instant of the strike, held (POS 1%, SCAN 0)",
         {**GRAIN, "sample_root": 60, "grain_position": 0.01, "grain_scan": 0.0, "grain_size": 60.0, "grain_density": 90.0,
          "grain_spray": 0.01}, keys(60, end=4.0), 4.0, None),
        ("Granular: from the ring back up to the strike (POS 90%, SCAN -1x)",
         {**GRAIN, "sample_root": 60, "grain_position": 0.9, "grain_scan": -1.0, "grain_size": 80.0, "grain_density": 60.0,
          "grain_spray": 0.01, "release": 0.05}, keys(60, end=4.45), 4.45, None)],
    "harmonic-ladder-C3": [
        ("Sample: each key climbs the ladder at its own speed, always from the bottom", {**SAMPLE, "sample_root": 48},
         [m for n, beat in TUNE for m in note(n, beat, beat + 0.95)], 8.0, None),
        ("Granular: POS is a tone control, turned up and down while the tune plays",
         {**GRAIN, "sample_root": 48, "grain_scan": 0.0, "grain_size": 90.0, "grain_density": 60.0, "grain_spray": 0.01},
         [m for n, beat in TUNE for m in note(n, beat, beat + 0.95)], 8.0, ladder_tone)],
}


def main() -> int:
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if not args:
        print(__doc__)
        return 2
    vst = plugin_path(args[0])
    out = Path(args[1] if len(args) > 1 else Path(__file__).with_name("granular-demo.wav"))
    out.parent.mkdir(parents=True, exist_ok=True)
    pieces, cues, t = [], [], 0.0
    with tempfile.TemporaryDirectory() as folder:
        files = {p.stem: p for p in write_all(pedalboard.load_plugin(vst), Path(folder))}
        for name in list(PARTS)[:1 if "--preview" in sys.argv else None]:
            for cue, params, notes, seconds, automation in PARTS[name]:
                audio = render(vst, params, [(m.time, m) for m in notes], automation, files[name], seconds + TAIL)
                played = audio[:, :int(seconds * SR)]
                audio = audio * 0.1 / np.sqrt(np.mean(played ** 2))
                pieces += [audio, np.zeros((2, int(GAP * SR)))]
                cues.append(f"{t:6.1f} s  {name}. {cue}")
                t += audio.shape[1] / SR + GAP
    mix = np.concatenate(pieces, axis=1)
    write(out, mix * 10 ** (-1.0 / 20) / np.abs(mix).max())
    out.with_suffix(".txt").write_text("\n".join(cues) + "\n", encoding="utf-8")
    print(f"Wrote {out} ({mix.shape[1] / SR:.1f} s) and its cue list:")
    print("\n".join(cues))
    return 0


if __name__ == "__main__":
    sys.exit(main())
