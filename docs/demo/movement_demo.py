# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""
Movement, pressure and chords: a demo of the v1.15 - v1.17 features (docs/demo/movement_demo.py).

Six A/B passes through the NeonSynth VST3. In each pass the same notes are rendered twice, once
with the new control at its default and once with it engaged, so what you hear changing is that
control alone:

  1. Grain spread     Frozen Choir: SIZE SPREAD and PAN SPREAD 0, then 70 %  (mono cloud -> wide cloud)
  2. Grain freeze     Frozen Choir: SCAN running, then FREEZE on (the scan head stops, the cloud holds)
  3. Aftertouch       Pressure Swell: the same pressure ramp with the AT routes at 0, then the preset's
                      routes (AT AMP 75 %, CUTOFF +2 oct, VIBRATO 35 cents)
  4. Chord steps      Sequenced Chord Progression: CHORD STEPS off (single notes), then on (chords)
  5. LFO feedback     Breathing Feedback: LFO FEEDBACK 0, then +80 % (the loops breathe with the LFO)
  6. Space            Hall Pad: dry, then REVERB and ECHO added

Not scripted: per-step probability is stored in the pattern, not in a host parameter, so a script
cannot set it. Set it in the window (Alt + drag on a step) and render with the session saved.

    python docs/demo/movement_demo.py path/to/NeonSynth.vst3 [out.wav] [--preview]

--preview renders passes 1 and 4 only. Needs the Python test requirements (numpy, mido, pedalboard).
The WAV is followed by a cue list (same name, .txt) with each half's start time.
"""
import re
import sys
import time
from pathlib import Path

import mido
import numpy as np
import pedalboard
from pedalboard.io import AudioFile

from render_presets import play

SR = 48000
BPM = 100.0
BEAT = 60.0 / BPM
BARS = 4
TAIL = 5.0   # after the last bar: the pads' 3 s releases and the reverb ring out
FADE = 0.3   # a short fade at the very end of each half, so nothing still sounding is cut
GAP = 0.6

# (title, preset, [(label, {parameter: value}), (label, {...})], events kind)
PASSES = [
    ("1. Grain spread", "Frozen Choir",
     [("size and pan spread 0 %", {"Grain Size Spread": 0.0, "Grain Pan Spread": 0.0}),
      ("size and pan spread 70 %", {"Grain Size Spread": 70.0, "Grain Pan Spread": 70.0})], "pad"),
    ("2. Grain freeze", "Frozen Choir",
     [("scan running", {"Grain Freeze": False}),
      ("freeze on", {"Grain Freeze": True})], "pad"),
    ("3. Aftertouch", "Pressure Swell",
     [("aftertouch routes off", {"AT Cutoff": 0.0, "AT Amp": 0.0, "AT Vibrato": 0.0}),
      ("aftertouch routes on", {})], "pressure"),
    ("4. Chord steps", "Sequenced Chord Progression",
     [("chord steps off", {"Chord Steps": False, "Sequencer Sync": False}),
      ("chord steps on", {"Chord Steps": True, "Sequencer Sync": False})], "seq"),
    ("5. LFO feedback", "Breathing Feedback",
     [("LFO feedback 0 %", {"LFO Feedback": 0.0}),
      ("LFO feedback +80 %", {"LFO Feedback": 80.0})], "pad"),
    ("6. Space", "Hall Pad",
     [("dry", {"Reverb Mix": 0.0, "Echo Mix": 0.0}),
      ("reverb and echo", {"Reverb Mix": 40.0, "Echo Mix": 25.0, "Echo Ping-Pong": True})], "pad"),
]
PREVIEW = [0, 3]


def plugin_path(vst: str) -> str:
    path = Path(vst).resolve()
    inner = path / "Contents" / "x86_64-win" / path.name
    return str(inner if sys.platform == "win32" and inner.is_file() else path)


def snake(name: str) -> str:
    return re.sub(r"[^a-z0-9]+", "_", name.lower()).strip("_")


def set_param(plugin, name: str, value) -> None:
    """Sets a parameter by the name the plugin shows (pedalboard exposes it in snake_case)."""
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
    """Loads a preset from a clean state: a different program first, so the load is always seen."""
    names = list(plugin.parameters["program"].valid_values)
    other = names[1] if names[0] == name or names[1] != name else names[2]
    set_program(plugin, other)
    set_program(plugin, name)


def events_for(kind: str) -> list:
    msgs = []
    if kind == "seq":
        # The preset's pattern plays by itself on the internal clock (SYNC off: a render has no
        # running host transport); no keys, so only the steps are heard.
        return msgs
    chords = [[48, 55, 60, 64], [45, 52, 57, 60], [41, 48, 53, 57], [43, 50, 55, 59]]
    for bar, notes in enumerate(chords * (BARS // 4 or 1)):
        t0 = bar * 4 * BEAT
        for n in notes:
            msgs.append(mido.Message("note_on", note=n, velocity=90, time=t0))
            msgs.append(mido.Message("note_off", note=n, velocity=0, time=t0 + 3.6 * BEAT))
        if kind == "pressure":
            steps = 24   # channel pressure rising 0 -> 127 over the bar's first three beats
            for i in range(steps):
                msgs.append(mido.Message("aftertouch", value=int(127 * i / (steps - 1)),
                                         time=t0 + 3 * BEAT * i / steps))
    return sorted(msgs, key=lambda m: m.time)


def main() -> int:
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    preview = "--preview" in sys.argv
    if not args:
        print(__doc__)
        return 2
    out = Path(args[1] if len(args) > 1 else Path(__file__).resolve().parent / "movement-demo.wav")
    out.parent.mkdir(parents=True, exist_ok=True)
    plugin = pedalboard.load_plugin(plugin_path(args[0]))

    bars_seconds = BARS * 4 * BEAT
    fade = np.cos(np.linspace(0.0, np.pi / 2, int(FADE * SR))) ** 2
    pieces, cues, t = [], [], 0.0
    for index in (PREVIEW if preview else range(len(PASSES))):
        title, preset, halves, kind = PASSES[index]
        events = events_for(kind)
        for label, settings in halves:
            load(plugin, preset)
            for name, value in settings.items():
                set_param(plugin, name, value)
            # The pattern runs on its own clock (the preset's TEMPO, not BPM): play 4 of its bars,
            # so it stops at the end of a cycle.
            length = BARS * 4 * 60.0 / float(plugin.sequencer_tempo) if kind == "seq" else bars_seconds
            audio = play(plugin, events, length)
            if kind == "seq":
                set_param(plugin, "Sequencer On", False)   # the pattern stops; its last step releases
            tail = plugin([], duration=TAIL, sample_rate=SR, num_channels=2, reset=False)
            audio = np.concatenate([audio, tail], axis=1)
            audio[:, -fade.size:] *= fade
            pieces += [audio, np.zeros((2, int(GAP * SR)), dtype=np.float32)]
            cues.append(f"{t:6.1f} s  {title}: {label}   ({preset})")
            t += audio.shape[1] / SR + GAP

    mix = np.concatenate(pieces, axis=1)
    peak = float(np.max(np.abs(mix)))
    if peak > 0.0:
        mix *= 10 ** (-1.0 / 20) / peak   # -1 dBFS, one gain for the whole file so A/B levels hold
    with AudioFile(str(out), "w", SR, 2, bit_depth=24) as f:
        f.write(mix)
    out.with_suffix(".txt").write_text("\n".join(cues) + "\n", encoding="utf-8")
    print(f"Wrote {out} ({mix.shape[1] / SR:.1f} s) and its cue list:")
    print("\n".join(cues))
    return 0


if __name__ == "__main__":
    sys.exit(main())
