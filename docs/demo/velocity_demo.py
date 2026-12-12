# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""
Velocity as a tone control: a demo of the v1.16.1 velocity routes (docs/demo/velocity_demo.py).

  1. Touch FM Keys     the same three notes (C3, C4, C5) at velocity 25, 55, 90 and 127: soft notes stay
                       round, hard ones get brighter (the preset's VEL routes to FM INDEX and the filter)
  2. Accent Fold Bass  the preset's own sequence, played with no keys: every step is equally loud
                       (AMP VEL 0 %), so the accents you hear are the fold's, not the level's

The velocity amounts are the presets' own; the script changes nothing but the MIDI velocity.

    python docs/demo/velocity_demo.py path/to/NeonSynth.vst3 [out.wav] [--preview]

--preview renders pass 1 only (CI's short form, tests/run_demos.py). The WAV is followed by a
cue list (same name, .txt).
Needs the Python test requirements (numpy, mido, pedalboard).
"""
import re
import sys
import time
from pathlib import Path

import mido
import numpy as np
import pedalboard
from pedalboard.io import AudioFile

SR = 48000
STEP = 0.9                       # seconds between notes
NOTES = [48, 60, 72]
VELOCITIES = [25, 55, 90, 127]
SEQ_SECONDS = 9.0
TAIL = 1.5
GAP = 0.6


def plugin_path(vst: str) -> str:
    path = Path(vst).resolve()
    inner = path / "Contents" / "x86_64-win" / path.name
    return str(inner if sys.platform == "win32" and inner.is_file() else path)


def snake(name: str) -> str:
    return re.sub(r"[^a-z0-9]+", "_", name.lower()).strip("_")


def set_param(plugin, name: str, value) -> None:
    key = snake(name)
    if key not in plugin.parameters:
        raise KeyError(f"no parameter {name!r}; the plugin offers {sorted(plugin.parameters)[:12]} ...")
    setattr(plugin, key, value)


def set_program(plugin, name: str) -> None:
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


def load(plugin, name: str) -> None:
    names = list(plugin.parameters["program"].valid_values)
    set_program(plugin, names[1] if names[1] != name else names[2])
    set_program(plugin, name)


def velocity_phrase() -> list:
    msgs, t = [], 0.0
    for velocity in VELOCITIES:
        for note in NOTES:
            msgs.append(mido.Message("note_on", note=note, velocity=velocity, time=t))
            msgs.append(mido.Message("note_off", note=note, velocity=0, time=t + 0.7))
            t += STEP
        t += 0.4   # a breath between velocity groups
    return msgs


def main() -> int:
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    preview = "--preview" in sys.argv
    if not args:
        print(__doc__)
        return 2
    out = Path(args[1] if len(args) > 1 else Path(__file__).resolve().parent / "velocity-demo.wav")
    out.parent.mkdir(parents=True, exist_ok=True)
    plugin = pedalboard.load_plugin(plugin_path(args[0]))

    phrase = velocity_phrase()
    phrase_seconds = max(m.time for m in phrase) + TAIL
    passes = [("1. Touch FM Keys: velocity " + ", ".join(map(str, VELOCITIES)),
               "Touch FM Keys", phrase, phrase_seconds, {})]
    if not preview:
        passes.append(("2. Accent Fold Bass: the sequence alone, every step equally loud",
                       "Accent Fold Bass", [], SEQ_SECONDS, {"Sequencer Sync": False}))

    pieces, cues, t = [], [], 0.0
    for label, preset, events, seconds, settings in passes:
        load(plugin, preset)
        for name, value in settings.items():
            set_param(plugin, name, value)
        audio = plugin(events, duration=seconds, sample_rate=SR, num_channels=2, reset=True)
        pieces += [audio, np.zeros((2, int(GAP * SR)), dtype=np.float32)]
        cues.append(f"{t:6.1f} s  {label}")
        t += audio.shape[1] / SR + GAP

    mix = np.concatenate(pieces, axis=1)
    peak = float(np.max(np.abs(mix)))
    if peak > 0.0:
        mix *= 10 ** (-1.0 / 20) / peak   # -1 dBFS, one gain for the whole file
    with AudioFile(str(out), "w", SR, 2, bit_depth=24) as f:
        f.write(mix)
    out.with_suffix(".txt").write_text("\n".join(cues) + "\n", encoding="utf-8")
    print(f"Wrote {out} ({mix.shape[1] / SR:.1f} s) and its cue list:")
    print("\n".join(cues))
    return 0


if __name__ == "__main__":
    sys.exit(main())
