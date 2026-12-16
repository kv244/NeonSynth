# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.

"""Plays notes, the mod wheel, a pitch bend and a sustain pedal with mido messages.

python 03_midi.py path/to/NeonSynth.vst3 [out_folder]
"""

import sys
import tempfile
from pathlib import Path

import mido
import numpy as np
import pedalboard
from pedalboard.io import AudioFile

SR = 48000
out = Path(sys.argv[2] if len(sys.argv) > 2 else tempfile.mkdtemp())

plugin = pedalboard.load_plugin(sys.argv[1])
plugin.waveform = "Sawtooth"
plugin.sustain = 0.8
plugin.release = 0.4

# time is in seconds from the start of the call to process()
events = [
    mido.Message("note_on", note=57, velocity=100, time=0.0),  # A3
    mido.Message("note_on", note=64, velocity=80, time=0.0),  # E4 with it
    mido.Message("control_change", control=1, value=0, time=0.5),  # mod wheel (CC 1)
    mido.Message("control_change", control=1, value=127, time=1.5),
    mido.Message("pitchwheel", pitch=-4096, time=2.0),  # a bend, -8192 to 8191
    mido.Message("pitchwheel", pitch=0, time=2.5),
    mido.Message(
        "control_change", control=64, value=127, time=2.6
    ),  # sustain pedal down
    mido.Message("note_off", note=57, time=2.8),
    mido.Message("note_off", note=64, time=2.8),
    mido.Message(
        "control_change", control=64, value=0, time=3.2
    ),  # the notes release here
]
audio = plugin.process(events, 4.5, SR, reset=True)  # (channels, samples), float32
assert audio.shape == (2, int(4.5 * SR))


def heard(a, b):
    return float(np.sqrt(np.mean(audio[:, int(a * SR) : int(b * SR)] ** 2)))


print(
    "held",
    heard(0.2, 2.8),
    "; on the pedal",
    heard(2.9, 3.1),
    "; after it",
    heard(4.0, 4.5),
)
assert min(heard(0.2, 2.8), heard(2.9, 3.1)) > 0.01 > heard(4.0, 4.5)

with AudioFile(str(out / "midi.wav"), "w", SR, 2, bit_depth=24) as f:
    f.write(audio)
print("wrote", out / "midi.wav")
