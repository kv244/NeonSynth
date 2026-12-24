# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""
The keys give the pitches: the arpeggiator demo (v1.18.3).

The pattern gives the rhythm and the held keys give the pitches. The NeonSynth VST3 is
rendered pass by pass, and each pass changes one thing:

  1 to 6    the six orders on one held chord, C3 E3 G3: Up, Down, Up-Down, Down-Up,
            As played (pressed G, C, E) and Random
  7 and 8   ARP OCT 2 and 4
  9         CHORD Minor 7: one key, one arpeggio
  10        slide steps with GLIDE (the preset Sliding Acid Arp)
  11        steps that play by chance (the pattern of Random Bell Arp, in Up order)
  12        HOLD: keys tapped one after another add up, until HOLD goes off

The sounds are factory presets; a pass sets only what its cue names. The WAV is followed by a
cue list (the same name, .txt) giving each pass's start time, to read along while listening.

    python docs/demo/arp_demo.py path/to/NeonSynth.vst3 [out.wav] [--preview]

--preview renders passes 1, 10 and 12 only (CI's short form, tests/run_demos.py).
Needs the Python test requirements (numpy, mido, pedalboard).
"""
import sys
from pathlib import Path

import numpy as np
import pedalboard
from pedalboard.io import AudioFile

from render_presets import SR, load, note, play, plugin_path

TAIL = 1.0     # after each pass, so its release and echo die away
GAP = 0.4      # silence between passes

C_TRIAD = [48, 52, 55]                       # C3 E3 G3
PLAIN = "One-Finger Min7 Arp"                # a short sawtooth pluck at 112 BPM, sixteenths
# (label, preset, settings by pedalboard name, keys in the order pressed, bars)
PASSES = [
    ("1. Up", PLAIN, {"chord": "Off", "arp": "Up", "arp_octaves": 1}, C_TRIAD, 2),
    ("2. Down", PLAIN, {"chord": "Off", "arp": "Down", "arp_octaves": 1}, C_TRIAD, 2),
    ("3. Up-Down: the end notes are not repeated", PLAIN, {"chord": "Off", "arp": "Up-Down", "arp_octaves": 1}, C_TRIAD, 2),
    ("4. Down-Up", PLAIN, {"chord": "Off", "arp": "Down-Up", "arp_octaves": 1}, C_TRIAD, 2),
    ("5. As played: pressed G, C, E", PLAIN, {"chord": "Off", "arp": "As played", "arp_octaves": 1}, [55, 48, 52], 2),
    ("6. Random", PLAIN, {"chord": "Off", "arp": "Random", "arp_octaves": 1}, C_TRIAD, 2),
    ("7. ARP OCT 2: Up over two octaves", PLAIN, {"chord": "Off", "arp": "Up", "arp_octaves": 2}, C_TRIAD, 2),
    ("8. ARP OCT 4: Up over four octaves", PLAIN, {"chord": "Off", "arp": "Up", "arp_octaves": 4}, C_TRIAD, 2),
    ("9. CHORD Minor 7: one key, A2", PLAIN, {}, [45], 2),
    ("10. Slide steps with GLIDE: C2, G2, D#2", "Sliding Acid Arp", {}, [36, 43, 39], 3),
    ("11. Chance: some steps drop out, the rest keep their order", "Random Bell Arp",
     {"arp": "Up", "arp_octaves": 2}, [60, 64, 67], 3),
    ("12. HOLD: tap C3 E3 G3, then B3, then D4; they add up until HOLD goes off", "Broken Chord Pad",
     {"hold": True}, None, 6),
]
PREVIEW = [0, 9, 11]


def taps(keys: list, at: float) -> list:
    """Each key pressed and let go at once, 30 ms apart."""
    return [event for i, key in enumerate(keys) for event in note(key, at + 0.03 * i, at + 0.03 * i + 0.02)]


def render_pass(plugin, names: list, preset: str, settings: dict, keys, bars: int) -> np.ndarray:
    load(plugin, names, preset)
    plugin.hold = False
    for name, value in settings.items():
        setattr(plugin, name, value)
    bar = 4 * 60.0 / float(plugin.sequencer_tempo)
    seconds = bars * bar
    if keys is None:   # HOLD: three sets of taps two bars apart, then HOLD off
        events = taps(C_TRIAD, 0.0) + taps([59], 2 * bar) + taps([62], 4 * bar)
    else:              # 10 ms apart, so As played has an order
        events = [e for i, key in enumerate(keys) for e in note(key, 0.01 * i, seconds - 0.02)]
    events.sort(key=lambda m: m.time)
    audio = play(plugin, events, seconds)
    plugin.hold = False
    tail = plugin([], duration=TAIL if keys is not None else 3.0, sample_rate=SR, num_channels=2, reset=False)
    audio = np.concatenate([audio, tail], axis=1)
    fade = np.cos(np.linspace(0.0, np.pi / 2, int(0.2 * SR))) ** 2
    audio[:, -fade.size:] *= fade
    return audio


def main() -> int:
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    preview = "--preview" in sys.argv
    if not args:
        print(__doc__)
        return 2
    out = Path(args[1] if len(args) > 1 else Path(__file__).resolve().parent / "arp-demo.wav")
    out.parent.mkdir(parents=True, exist_ok=True)

    plugin = pedalboard.load_plugin(plugin_path(args[0]))
    names = list(plugin.parameters["program"].valid_values)

    pieces, cues, t = [], [], 0.0
    for index in (PREVIEW if preview else range(len(PASSES))):
        label, preset, settings, keys, bars = PASSES[index]
        audio = render_pass(plugin, names, preset, settings, keys, bars)
        pieces += [audio, np.zeros((2, int(GAP * SR)), dtype=np.float32)]
        cues.append(f"{t:6.1f} s  {label}   ({preset})")
        t += audio.shape[1] / SR + GAP

    mix = np.concatenate(pieces, axis=1)
    peak = float(np.max(np.abs(mix)))
    if peak > 0.0:
        mix *= 10 ** (-1.0 / 20) / peak   # normalise to -1 dBFS, one gain for every pass
    with AudioFile(str(out), "w", SR, 2, bit_depth=24) as f:
        f.write(mix)
    out.with_suffix(".txt").write_text("\n".join(cues) + "\n", encoding="utf-8")
    print(f"Wrote {out} ({mix.shape[1] / SR:.1f} s) and its cue list:")
    print("\n".join(cues))
    return 0


if __name__ == "__main__":
    sys.exit(main())
