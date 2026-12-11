# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""
Favourites reel: renders the factory presets you have marked with the heart (v1.17.2).

v1.17.2 keeps favourites in Documents/NeonSynth/Favourites.txt, one line each: "factory:<name>"
or "user:<name>" (plus a "setting:favourites-only" line). This script reads that file and
renders every factory favourite through the NeonSynth VST3 on the same held chord, one after
the other, into one WAV with a cue list (same name, .txt). User presets are skipped (they are
files, not programs) and listed. Sequence presets play their own pattern as well.

    python docs/demo/favourites_reel.py path/to/NeonSynth.vst3 [out.wav] [--file Favourites.txt] [--preview]

--file defaults to ~/Documents/NeonSynth/Favourites.txt. --preview renders the first two only
(CI's short form, tests/run_demos.py, which writes a small Favourites.txt of its own).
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
CHORD = [48, 55, 60, 64]   # C3 G3 C4 E4
HOLD = 2.2                 # seconds the chord is held
TAIL = 1.3                 # release, chorus, echo and reverb tails
GAP = 0.4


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
    """A different program first, so the load is always seen."""
    names = list(plugin.parameters["program"].valid_values)
    set_program(plugin, names[1] if names[1] != name else names[2])
    set_program(plugin, name)


def read_favourites(path: Path) -> tuple:
    factory, user = [], []
    for line in path.read_text(encoding="utf-8").splitlines():
        kind, _, name = line.strip().partition(":")
        if kind == "factory" and name:
            factory.append(name)
        elif kind == "user" and name:
            user.append(name)
    return factory, user


def main() -> int:
    flags = {"--preview"}
    argv = sys.argv[1:]
    fav_file = Path.home() / "Documents" / "NeonSynth" / "Favourites.txt"
    if "--file" in argv:
        i = argv.index("--file")
        fav_file = Path(argv[i + 1])
        del argv[i:i + 2]
    args = [a for a in argv if a not in flags]
    preview = "--preview" in argv
    if not args:
        print(__doc__)
        return 2
    if not fav_file.is_file():
        print(f"No favourites file at {fav_file}: heart a preset in NeonSynth first, or pass --file.")
        return 1
    factory, user = read_favourites(fav_file)
    out = Path(args[1] if len(args) > 1 else Path(__file__).resolve().parent / "favourites-reel.wav")
    out.parent.mkdir(parents=True, exist_ok=True)

    plugin = pedalboard.load_plugin(plugin_path(args[0]))
    known = set(plugin.parameters["program"].valid_values)
    chosen = [n for n in factory if n in known]
    notes = [f"skipped (not a factory preset in this build): {n}" for n in factory if n not in known]
    notes += [f"skipped (user preset): {n}" for n in user]
    if not chosen:
        print("No factory favourites to render.\n" + "\n".join(notes))
        return 1
    if preview:
        chosen = chosen[:2]

    events = [mido.Message("note_on", note=n, velocity=90, time=0.0) for n in CHORD]
    events += [mido.Message("note_off", note=n, velocity=0, time=HOLD) for n in CHORD]
    pieces, cues, t = [], [], 0.0
    for name in chosen:
        load(plugin, name)
        audio = plugin(events, duration=HOLD + TAIL, sample_rate=SR, num_channels=2, reset=True)
        pieces += [audio, np.zeros((2, int(GAP * SR)), dtype=np.float32)]
        cues.append(f"{t:6.1f} s  {name}")
        t += audio.shape[1] / SR + GAP

    mix = np.concatenate(pieces, axis=1)
    peak = float(np.max(np.abs(mix)))
    if peak > 0.0:
        mix *= 10 ** (-1.0 / 20) / peak   # -1 dBFS, one gain for the whole reel
    with AudioFile(str(out), "w", SR, 2, bit_depth=24) as f:
        f.write(mix)
    out.with_suffix(".txt").write_text("\n".join(cues + notes) + "\n", encoding="utf-8")
    print(f"Wrote {out} ({mix.shape[1] / SR:.1f} s) and its cue list:")
    print("\n".join(cues + notes))
    return 0


if __name__ == "__main__":
    sys.exit(main())
