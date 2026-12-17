# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.

"""Renders offline in 25 ms chunks, moving the cutoff between chunks (an automation lane).

python 04_chunks.py path/to/NeonSynth.vst3 [out_folder]
"""

import sys
import tempfile
from pathlib import Path

import mido
import numpy as np
import pedalboard
from pedalboard.io import AudioFile

SR = 48000
STEP = 0.025  # seconds per chunk: how often the "knob" moves
SECONDS = 4.0
out = Path(sys.argv[2] if len(sys.argv) > 2 else tempfile.mkdtemp())

plugin = pedalboard.load_plugin(sys.argv[1])
plugin.waveform = "Sawtooth"
plugin.sustain = 1.0

# Whole samples, so that a message a rounding error before a chunk's end is not lost:
# each message goes to the chunk its sample falls in, with its time inside that chunk.
chunk = int(round(STEP * SR))
chunks = int(round(SECONDS / STEP))
queued = [[] for _ in range(chunks)]
for key, on, off in [(45, 0.0, 3.5), (52, 0.0, 3.5)]:
    for message, when in [
        (mido.Message("note_on", note=key, velocity=100), on),
        (mido.Message("note_off", note=key), off),
    ]:
        sample = int(round(when * SR))
        index = min(chunks - 1, sample // chunk)
        queued[index].append(message.copy(time=(sample - index * chunk) / SR))

pieces = []
for index in range(chunks):
    t = index * STEP
    plugin.cutoff = 200.0 * (40.0) ** (t / SECONDS)  # 200 Hz to 8 kHz, exponential
    messages = sorted(queued[index], key=lambda m: m.time)
    pieces.append(plugin.process(messages, STEP, SR, buffer_size=256, reset=index == 0))
audio = np.concatenate(pieces, axis=1)
assert audio.shape == (2, chunks * chunk)


def bright(a, b):
    """The share of the power above 2 kHz between a and b seconds."""
    mono = audio[:, int(a * SR) : int(b * SR)].sum(axis=0)
    power = np.abs(np.fft.rfft(mono * np.hanning(len(mono)))) ** 2
    freqs = np.fft.rfftfreq(len(mono), 1 / SR)
    return power[freqs > 2000].sum() / power.sum()


print("above 2 kHz: first second", bright(0.2, 1.0), "last second", bright(2.5, 3.5))
assert bright(2.5, 3.5) > 10 * bright(0.2, 1.0)

with AudioFile(str(out / "chunks.wav"), "w", SR, 2, bit_depth=24) as f:
    f.write(audio)
