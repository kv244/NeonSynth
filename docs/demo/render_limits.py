# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""
A musical clip of each limits preset (programs 124-135, v1.18.2): the clips the GitHub page plays
in its "At the limits" section.

Where render_presets.py plays every preset on the same held chord, this plays each limits preset
the way it is meant to be heard: a phrase written for it (one finger on a CHORD preset, pressure
swells on the aftertouch presets, a melody with velocity steps on the leads, four keys on Clangor
Choir), or the preset's own sequence for the Sequence presets, then its tail. Each clip is
trimmed where it falls 60 dB below its peak, faded over 250 ms and normalised to -1 dBFS, like
render_presets.py, so the clips compare side by side.

    python docs/demo/render_limits.py path/to/NeonSynth.vst3 [out_folder] [--preview]

Writes 125-event-horizon.wav ... 136-total-signal-path.wav (48 kHz, 24-bit stereo; numbered as in the
preset menu, like demos/presets/) into the folder
(default build/demo-wav/limits). --preview renders the first clip only (CI's short form,
tests/run_demos.py). render_all.py turns the clips into demos/limits/*.mp3 for the page.
About 4 minutes. Needs the Python test requirements (numpy, mido, pedalboard).
"""
import sys
from pathlib import Path

import mido
import numpy as np
import pedalboard
from pedalboard.io import AudioFile

from render_presets import load, note, plugin_path, slug

SR = 48000
FIRST = 124   # program number of the first limits preset


def sweep(start: float, length: float, lo: int = 0, hi: int = 120, steps: int = 32) -> list:
    """Channel pressure moving from lo to hi over `length` seconds."""
    return [mido.Message("aftertouch", value=int(lo + (hi - lo) * i / (steps - 1)), time=start + length * i / steps)
            for i in range(steps)]


def event_horizon():        # Maj7 on one finger, pressure on the second chord
    return note(48, 0, 7.5) + note(45, 8, 15.5) + sweep(9, 4) + sweep(13, 2.5, 120, 0), 16


def cloud():
    return note(50, 0, 5.8, 90) + note(45, 6, 11.8, 90) + note(48, 12, 17.8, 90), 18


def sequence16():           # the preset's own sequence, no keys
    return [], 16


def sequence12():
    return [], 12


def chaos():
    melody = [(60, 0, 2), (63, 1.8, 3), (67, 2.8, 3.6), (70, 3.4, 4.2), (72, 4.0, 7.0), (70, 6.9, 7.6),
              (67, 7.5, 8.2), (63, 8.1, 8.8), (65, 8.7, 12)]
    events = []
    for i, (n, on, off) in enumerate(melody):
        events += note(n, on, off, [70, 90, 110, 127][i % 4])
    return events + sweep(4.5, 2.0) + sweep(6.6, 0.3, 120, 0) + sweep(9, 2.5), 12.5


def clangor():              # the same chord shape in C, F#, A and D: a different clang in each
    events = []
    for i, n in enumerate([48, 54, 45, 50]):
        events += note(n, i * 4, i * 4 + 3.8, 90)
    return events, 16


def nebula():
    return note(48, 0, 5, 110) + note(55, 6, 10, 90) + note(36, 11, 16, 127), 16


def tectonic():
    line = [(36, 120), (36, 60), (48, 90), (36, 127), (43, 70), (46, 110), (36, 60), (34, 127)]
    events = []
    for bar in range(4):
        for i, (n, v) in enumerate(line):
            t = bar * 4 + i * 0.5
            events += note(n, t, t + (0.55 if i in (2, 5) else 0.4), v)   # 3rd and 6th overlap: legato glides
    return events, 16


def pressure():
    events = note(60, 0, 4.8, 60) + sweep(0.5, 3.0) + sweep(3.6, 1.0, 120, 0)
    events += note(67, 5, 9.8, 127) + sweep(5.5, 3.0) + sweep(8.6, 1.0, 120, 0)
    events += note(64, 10, 15, 100) + sweep(10.2, 1.5) + sweep(12, 0.4, 120, 30) + sweep(12.5, 1.5, 30, 127)
    return events, 15.5


def total():
    return note(48, 0, 4.8, 50) + note(53, 5, 10.8, 127) + sweep(6, 3) + sweep(9.5, 1.2, 120, 0) + note(46, 11, 16, 90), 16.5


# name: (phrase, seconds of tail after it), in program order from FIRST
PHRASES = {
    "Event Horizon": (event_horizon, 8), "Tuned Cloud Cathedral": (cloud, 8),
    "Probability Acid Storm": (sequence16, 3), "Inharmonic Bell Garden": (sequence16, 5),
    "Chaos Fold Lead": (chaos, 3), "Clangor Choir": (clangor, 6), "Comb Nebula": (nebula, 8),
    "Tectonic Sub": (tectonic, 2), "Harmonic Minor Machine": (sequence16, 4), "Pressure Beast": (pressure, 3),
    "Carved Fourier Pulse": (sequence12, 3), "Total Signal Path": (total, 6),
}


def render(plugin, names: list, name: str) -> np.ndarray:
    phrase, tail = PHRASES[name]
    plugin.scale = "Off"   # host name "Scale" (v1.18.1); a preset without a scale keeps the one set before
    load(plugin, names, name)
    events, seconds = phrase()
    sequenced = bool(plugin.sequencer_on)
    if sequenced:
        plugin.sequencer_sync = False   # run on the preset's own tempo, not the host's transport
    a = plugin(events, duration=seconds, sample_rate=SR, num_channels=2, reset=True)
    if sequenced:
        plugin.sequencer_on = False     # stop the pattern, let the last notes ring out
    b = plugin([], duration=tail, sample_rate=SR, num_channels=2, reset=False)
    audio = np.concatenate([a, b], axis=1)
    level = np.max(np.abs(audio), axis=0)
    loud = np.nonzero(level > level.max() * 10 ** (-60 / 20))[0]
    fade = np.cos(np.linspace(0, np.pi / 2, int(0.25 * SR))) ** 2
    audio = audio[:, :min(audio.shape[1], loud[-1] + int(0.3 * SR) + fade.size)]
    audio[:, -fade.size:] *= fade
    return audio * (10 ** (-1 / 20) / float(np.abs(audio).max()))


def main() -> int:
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if not args:
        print(__doc__)
        return 2
    out = Path(args[1]) if len(args) > 1 else Path(__file__).resolve().parents[2] / "build" / "demo-wav" / "limits"
    out.mkdir(parents=True, exist_ok=True)
    plugin = pedalboard.load_plugin(plugin_path(args[0]))
    names = list(plugin.parameters["program"].valid_values)
    missing = [n for n in PHRASES if n not in names]
    if missing:
        print(f"the plug-in has no preset {', '.join(missing)}: build it from v1.18.2 or later", file=sys.stderr)
        return 1
    todo = list(PHRASES)[:1] if "--preview" in sys.argv else list(PHRASES)
    for number, name in enumerate(todo, start=FIRST):
        if names.index(name) != number:
            print(f"{name} is program {names.index(name)}, expected {number}", file=sys.stderr)
            return 1
        audio = render(plugin, names, name)
        path = out / f"{number + 1}-{slug(name)}.wav"   # menu number, as in demos/presets/
        with AudioFile(str(path), "w", SR, 2, bit_depth=24) as f:
            f.write(audio)
        print(f"{path.name}: {audio.shape[1] / SR:.1f} s", flush=True)
    return 0


if __name__ == "__main__":
    sys.exit(main())
