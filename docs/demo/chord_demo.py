# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""
One finger, many harmonies: the CHORD demo (v1.17.0).

The same four keys, C - A - F - G, one at a time as a single finger would play them, are
rendered five times through the NeonSynth VST3, each time with a different CHORD setting.
Nothing else changes between the passes, so what you hear changing is the harmony alone:

  1. Off                  the melody as played: four single notes
  2. Major                every key a major triad; A major's C# and the others' thirds
                          step outside C major (parallel chords, as on an organ's chord button)
  3. Min7                 every key a minor seventh: the same parallel motion, house and dub colour
  4. Diatonic, C major    the scale chooses each chord: C, Am, F, G (I - vi - IV - V)
  5. Diatonic, C Dorian   the same keys in another mode: Cm, Adim, F, Gm

Passes 4 and 5 are the lesson: Diatonic builds each triad from KEY and SCALE (the root, then
the scale notes two and four degrees above it), so one scale change recolours the whole
progression while the fingers do exactly the same thing.

The sound is the factory preset "Major Key Progression" (FM keys); each pass then sets only
CHORD, KEY and SCALE. The WAV is followed by a cue list (the same name, .txt) giving each pass's
start time, to read along while listening.

    python docs/demo/chord_demo.py path/to/NeonSynth.vst3 [out.wav] [--preview]

--preview renders passes 1 and 4 only (CI's short form, tests/run_demos.py).
Needs the Python test requirements (numpy, mido, pedalboard).
"""
import sys
import time
from pathlib import Path

import mido
import numpy as np
import pedalboard
from pedalboard.io import AudioFile

SR = 48000
BPM = 100.0
BEAT = 60.0 / BPM
KEYS = [48, 45, 41, 43]   # C3, A2, F2, G2: one bar each, played on beats 1 and 3
TAIL = 1.5                # seconds after each pass, so its release and chorus die away
GAP = 0.5                 # silence between passes

# (label, CHORD, KEY, SCALE), as the plugin names its choices
PASSES = [
    ("1. Off: the melody alone", "Off", "C", "Off"),
    ("2. Major: parallel major triads", "Major", "C", "Off"),
    ("3. Min7: parallel minor sevenths", "Min7", "C", "Off"),
    ("4. Diatonic, C major: C Am F G (I vi IV V)", "Diatonic", "C", "Major"),
    ("5. Diatonic, C Dorian: Cm Adim F Gm", "Diatonic", "C", "Dorian"),
]
PREVIEW = [0, 3]


def plugin_path(vst: str) -> str:
    """The bundle, or on Windows the DLL inside it (as tests/run_demos.py loads it)."""
    path = Path(vst).resolve()
    inner = path / "Contents" / "x86_64-win" / path.name
    return str(inner if sys.platform == "win32" and inner.is_file() else path)


def set_program(plugin, name: str) -> None:
    """Chooses a factory preset and waits until it has loaded: a program change from pedalboard's
    thread is applied on the message thread, a moment later (see tests/compare_versions.py)."""
    def snapshot() -> tuple:
        return tuple(p.raw_value for p in plugin.parameters.values())

    before = snapshot()
    plugin.program = name
    previous, steady = None, 0
    for _ in range(60):
        time.sleep(0.05)
        now = snapshot()
        steady = steady + 1 if now == previous and now != before else 0
        if steady >= 2:
            return
        previous = now
    raise RuntimeError(f"preset {name!r} did not finish loading within 3 s")


def phrase() -> list:
    """The single-finger phrase: each key held for a little under two beats, twice per bar."""
    events, t = [], 0.0
    for key in KEYS:
        for _ in range(2):
            events.append(mido.Message("note_on", note=key, velocity=100, time=t))
            events.append(mido.Message("note_off", note=key, velocity=0, time=t + 1.8 * BEAT))
            t += 2 * BEAT
    return events


def main() -> int:
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    preview = "--preview" in sys.argv
    if not args:
        print(__doc__)
        return 2
    out = Path(args[1] if len(args) > 1 else Path(__file__).resolve().parent / "chord-demo.wav")
    out.parent.mkdir(parents=True, exist_ok=True)

    plugin = pedalboard.load_plugin(plugin_path(args[0]))
    names = list(plugin.parameters["program"].valid_values)
    set_program(plugin, names[1])   # a fresh instance reports program 0; choose another first
    set_program(plugin, "Major Key Progression")

    events = phrase()
    seconds = len(KEYS) * 4 * BEAT + TAIL
    pieces, cues, t = [], [], 0.0
    for index in (PREVIEW if preview else range(len(PASSES))):
        label, chord, key, scale = PASSES[index]
        plugin.chord = chord
        plugin.sequencer_key = key
        plugin.sequencer_scale = scale
        audio = plugin(events, duration=seconds, sample_rate=SR, num_channels=2, reset=True)
        pieces += [audio, np.zeros((2, int(GAP * SR)), dtype=np.float32)]
        cues.append(f"{t:6.1f} s  {label}")
        t += audio.shape[1] / SR + GAP

    mix = np.concatenate(pieces, axis=1)
    peak = float(np.max(np.abs(mix)))
    if peak > 0.0:
        mix *= 10 ** (-1.0 / 20) / peak   # normalise to -1 dBFS, the same for every pass
    with AudioFile(str(out), "w", SR, 2, bit_depth=24) as f:
        f.write(mix)
    out.with_suffix(".txt").write_text("\n".join(cues) + "\n", encoding="utf-8")
    print(f"Wrote {out} ({mix.shape[1] / SR:.1f} s) and its cue list:")
    print("\n".join(cues))
    return 0


if __name__ == "__main__":
    sys.exit(main())
