# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""
A listening tour of the v1.17.0 factory library: the 41 presets added in programs 59-99.

Each preset is played on the same held chord (C3 G3 C4 E4) and rendered one after the other into
one WAV, with a cue list (same name, .txt) giving each start time and its peak level; a preset
that renders silent is flagged. Presets built on a sequence play their own pattern as well, and
CHORD presets turn the chord into their own harmony, so some stack more than others: it is a
tour, not a level-matched comparison.

    python docs/demo/factory_library_tour.py path/to/NeonSynth.vst3 [out.wav] [--preview]

--preview renders the first two and the last preset (CI's short form, tests/run_demos.py). The
bank must hold "Sequenced Chord Progression" as program 99 (later releases append after it);
otherwise the script stops rather than guess.
Needs the Python test requirements (numpy, mido, pedalboard).
"""
import math
import sys
import time
from pathlib import Path

import mido
import numpy as np
import pedalboard
from pedalboard.io import AudioFile

SR = 48000
CHORD = [48, 55, 60, 64]
HOLD = 2.2
TAIL = 1.3
GAP = 0.3
NEW_IN_V1170 = 41


def plugin_path(vst: str) -> str:
    path = Path(vst).resolve()
    inner = path / "Contents" / "x86_64-win" / path.name
    return str(inner if sys.platform == "win32" and inner.is_file() else path)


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
    # No host transport runs under pedalboard: a synced sequence never starts (Whole-Tone Dream and
    # Latched Transpose rendered silent). Free-running, it plays at the preset's own seqTempo.
    plugin.sequencer_sync = False


def main() -> int:
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    preview = "--preview" in sys.argv
    if not args:
        print(__doc__)
        return 2
    out = Path(args[1] if len(args) > 1 else Path(__file__).resolve().parent / "factory-library-tour.wav")
    out.parent.mkdir(parents=True, exist_ok=True)

    plugin = pedalboard.load_plugin(plugin_path(args[0]))
    names = list(plugin.parameters["program"].valid_values)
    if len(names) < 100 or names[99] != "Sequenced Chord Progression":
        raise RuntimeError(f"expected the v1.17.0 bank (program 99 'Sequenced Chord Progression'); "
                           f"got {len(names)} programs, program 99 {names[min(99, len(names) - 1)]!r}")
    tour = names[100 - NEW_IN_V1170:100]   # later releases append after 99
    if preview:
        tour = tour[:2] + tour[-1:]

    events = [mido.Message("note_on", note=n, velocity=90, time=0.0) for n in CHORD]
    events += [mido.Message("note_off", note=n, velocity=0, time=HOLD) for n in CHORD]
    pieces, cues, t = [], [], 0.0
    for name in tour:
        load(plugin, name)
        audio = plugin(events, duration=HOLD + TAIL, sample_rate=SR, num_channels=2, reset=True)
        peak = float(np.max(np.abs(audio)))
        db = 20 * math.log10(peak) if peak > 1e-9 else float("-inf")
        flag = "  SILENT" if db < -90 else ""
        cues.append(f"{t:6.1f} s  {name}   peak {db:6.1f} dBFS{flag}")
        pieces += [audio, np.zeros((2, int(GAP * SR)), dtype=np.float32)]
        t += audio.shape[1] / SR + GAP

    mix = np.concatenate(pieces, axis=1)
    peak = float(np.max(np.abs(mix)))
    if peak > 0.0:
        mix *= 10 ** (-1.0 / 20) / peak
    with AudioFile(str(out), "w", SR, 2, bit_depth=24) as f:
        f.write(mix)
    out.with_suffix(".txt").write_text("\n".join(cues) + "\n", encoding="utf-8")
    print(f"Wrote {out} ({mix.shape[1] / SR:.1f} s) and its cue list (peaks are before the file's -1 dBFS gain):")
    print("\n".join(cues))
    return 0


if __name__ == "__main__":
    sys.exit(main())
