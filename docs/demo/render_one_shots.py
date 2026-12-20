# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""
Sample-ready one-shots of the limits presets (programs 124-135, v1.18.2), for LOAD in the
Sample and Granular sources.

Each preset plays one held C4 (MIDI 60) at velocity 100 for 6 s, then its release; dry (ECHO and
REVERB MIX at 0, the sequencer off, so the four Sequence presets play their patch as one held
note); chorus, CHARACTER and the preset's own modulation stay. Pressure Beast gets channel
pressure swelling in over 2 s, since its level and brightness come from pressure. The end is
trimmed where the sound falls 60 dB below its peak, with a 50 ms fade, and the clip is
normalised to -1 dBFS. Written as mono 24-bit FLAC: NeonSynth averages any file to mono when it
loads it, so a mono file is what it plays, at under half a WAV's size.

    python docs/demo/render_one_shots.py path/to/NeonSynth.vst3 [out_folder]

The default folder is demos/samples/. Needs numpy, mido and pedalboard (the test requirements).
"""
import sys
from pathlib import Path

import mido
import numpy as np
import pedalboard
from pedalboard.io import AudioFile

from render_presets import load, plugin_path, slug

SR = 48000
HOLD = 6.0
FIRST = 124   # program number of the first limits preset
NAMES = ["Event Horizon", "Tuned Cloud Cathedral", "Probability Acid Storm", "Inharmonic Bell Garden",
         "Chaos Fold Lead", "Clangor Choir", "Comb Nebula", "Tectonic Sub", "Harmonic Minor Machine",
         "Pressure Beast", "Carved Fourier Pulse", "Total Signal Path"]


def one_shot(plugin, names: list, name: str) -> np.ndarray:
    plugin.scale = "Off"   # host name "Scale" (v1.18.2); a preset without a scale keeps the one set before
    load(plugin, names, name)
    plugin.sequencer_on = False
    plugin.echo_mix = 0.0
    plugin.reverb_mix = 0.0
    events = [mido.Message("note_on", note=60, velocity=100, time=0.0),
              mido.Message("note_off", note=60, velocity=0, time=HOLD)]
    if name == "Pressure Beast":
        events += [mido.Message("aftertouch", value=int(110 * k / 23), time=0.3 + 2.0 * k / 24) for k in range(24)]
    seconds = HOLD + min(float(plugin.release), 6.0) + 1.0
    audio = plugin(events, duration=seconds, sample_rate=SR, num_channels=2, reset=True).mean(axis=0)
    loud = np.nonzero(np.abs(audio) > np.abs(audio).max() * 1e-3)[0]
    audio = audio[:loud[-1] + int(0.05 * SR)]
    fade = np.cos(np.linspace(0.0, np.pi / 2, int(0.05 * SR))) ** 2
    audio[-fade.size:] *= fade
    return (audio * (10 ** (-1 / 20) / np.abs(audio).max()))[np.newaxis, :]


def main() -> int:
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    out = Path(sys.argv[2] if len(sys.argv) > 2 else Path(__file__).resolve().parents[2] / "demos" / "samples")
    out.mkdir(parents=True, exist_ok=True)
    plugin = pedalboard.load_plugin(plugin_path(sys.argv[1]))
    names = list(plugin.parameters["program"].valid_values)
    missing = [n for n in NAMES if n not in names]
    if missing:
        print(f"this build has no preset named {missing}: build v1.18.2 or later", file=sys.stderr)
        return 1
    for number, name in enumerate(NAMES, start=FIRST):
        audio = one_shot(plugin, names, name)
        path = out / f"{number}-{slug(name)}-C4.flac"
        with AudioFile(str(path), "w", SR, 1, bit_depth=24) as f:
            f.write(audio)
        print(f"  {path.name}  ({audio.shape[1] / SR:.1f} s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
