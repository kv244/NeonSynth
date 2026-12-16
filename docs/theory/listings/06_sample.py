# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.

"""Loads a sample into the session: the WAV goes into the state as 24-bit FLAC.

python 06_sample.py path/to/NeonSynth.vst3 [out_folder]
"""

import re
import sys
import tempfile
from pathlib import Path
from xml.sax.saxutils import quoteattr

import mido
import numpy as np
import pedalboard
from pedalboard.io import AudioFile

from neonstate import edit_state, embedded_flac

SR = 48000
out = Path(sys.argv[2] if len(sys.argv) > 2 else tempfile.mkdtemp())

# A one-second sample made here: a decaying A3 (220 Hz) with a few overtones.
t = np.arange(SR) / SR
tone = (
    sum(np.sin(2 * np.pi * 220 * k * t) / k for k in (1, 2, 3, 5))
    * np.exp(-3 * t)
    * 0.3
)
wav = out / "pluck.wav"
with AudioFile(str(wav), "w", SR, 1, bit_depth=24) as f:
    f.write(tone.astype(np.float32)[None, :])

plugin = pedalboard.load_plugin(sys.argv[1])
element = f"<Sample name={quoteattr(wav.name)} flac={quoteattr(embedded_flac(wav))}/>"
edit_state(
    plugin, lambda xml: re.sub(r"<Sample\b[^>]*/>", lambda _: element, xml, count=1)
)

# The plug-in reads the sample when the state is set; the proof is in the sound, below.
plugin.source = "Sample"
plugin.sample_root = 57  # the sample is an A3: key 57 plays it unshifted
plugin.sample_loop = "One-shot"


def play(key):
    messages = [
        mido.Message("note_on", note=key, velocity=100, time=0.0),
        mido.Message("note_off", note=key, time=0.8),
    ]
    return plugin.process(messages, 1.2, SR, reset=True)


def pitch(audio):
    mono = audio.sum(axis=0)[: SR // 2]
    spectrum = np.abs(np.fft.rfft(mono * np.hanning(len(mono))))
    return float(np.argmax(spectrum)) * SR / len(mono)


a3, a4 = play(57), play(69)
print("A3 plays at", round(pitch(a3)), "Hz; A4 at", round(pitch(a4)), "Hz")
assert abs(pitch(a3) - 220) < 6 and abs(pitch(a4) - 440) < 12
