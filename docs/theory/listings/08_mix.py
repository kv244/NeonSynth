# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.

"""Renders three stems, one plug-in instance each, and mixes them to a WAV.

python 08_mix.py path/to/NeonSynth.vst3 [out_folder]
"""

import sys
import tempfile
from pathlib import Path

import mido
import numpy as np
import pedalboard
from pedalboard.io import AudioFile

SR = 48000
BPM = 100.0
BEAT = 60.0 / BPM
out = Path(sys.argv[2] if len(sys.argv) > 2 else tempfile.mkdtemp())


def stem(params, notes, seconds):
    """notes: (key, start beat, beats, velocity). One instance per stem."""
    plugin = pedalboard.load_plugin(sys.argv[1])
    for name, value in params.items():
        plugin.parameters[name]  # a misspelt name is an error
        setattr(plugin, name, value)
    messages = []
    for key, start, length, velocity in notes:
        messages.append(
            mido.Message("note_on", note=key, velocity=velocity, time=start * BEAT)
        )
        messages.append(
            mido.Message("note_off", note=key, time=(start + length) * BEAT)
        )
    return plugin.process(
        sorted(messages, key=lambda m: m.time), seconds, SR, reset=True
    )


SECONDS = 8 * BEAT + 2.0
bass = stem(
    dict(source="Random", cutoff=400.0, attack=0.004, release=0.2),
    [(33, 0, 1, 110), (33, 2, 1, 100), (36, 4, 1, 110), (31, 6, 1, 100)],
    SECONDS,
)
pad = stem(
    dict(waveform="Sawtooth", cutoff=1500.0, attack=0.4, release=1.2, stereo_width=1.0),
    [(57, 0, 8, 70), (60, 0, 8, 70), (64, 0, 8, 70)],
    SECONDS,
)
lead = stem(
    dict(waveform="Square", cutoff=3000.0, glide=60.0, voices=1),
    [(76, 1, 1, 100), (74, 2, 0.5, 90), (72, 2.5, 1.5, 95), (69, 5, 2, 100)],
    SECONDS,
)

mix = 0.5 * bass + 0.3 * pad + 0.35 * lead  # a gain per stem, then the sum
mix *= 10 ** (-1 / 20) / np.abs(mix).max()  # peak at -1 dBFS
for name, audio in [("bass", bass), ("pad", pad), ("lead", lead), ("mix", mix)]:
    assert np.isfinite(audio).all() and abs(audio).max() > 0.01, (
        f"{name} is silent or broken"
    )
    with AudioFile(str(out / f"{name}.wav"), "w", SR, 2, bit_depth=24) as f:
        f.write(np.ascontiguousarray(audio, dtype=np.float32))
print("wrote", out / "mix.wav", "peak", float(abs(mix).max()))
