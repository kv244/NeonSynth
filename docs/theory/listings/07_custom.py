# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.

"""Sets CUSTOM's 32 harmonics (levels and phases) through the state, and measures them.

python 07_custom.py path/to/NeonSynth.vst3
"""

import sys

import mido
import numpy as np
import pedalboard

from neonstate import edit_state

SR = 48000
A3 = 220.0

# Level 1/k on odd k and 0 on even k is a square wave's series; phases are radians.
levels = [1.0 / k if k % 2 else 0.0 for k in range(1, 33)]
phases = [0.0] * 32
element = '<Harmonics levels="{}" phases="{}"/>'.format(
    " ".join(f"{x:.8g}" for x in levels), " ".join(f"{x:.8g}" for x in phases)
)

plugin = pedalboard.load_plugin(sys.argv[1])
edit_state(plugin, lambda xml: xml.replace("</Parameters>", element + "</Parameters>"))
plugin.custom = True  # play the harmonics instead of the waveform
plugin.harmonics = 32  # how many of them (1 to 32)
plugin.filter_enabled = False

messages = [
    mido.Message("note_on", note=57, velocity=100, time=0.0),
    mido.Message("note_off", note=57, time=1.5),
]
audio = plugin.process(messages, 2.0, SR, reset=True)
mono = audio.sum(axis=0)[SR // 2 : SR + SR // 2]  # one second, a whole number of cycles
spectrum = np.abs(np.fft.rfft(mono * np.hanning(len(mono))))


def level(k):
    return float(spectrum[int(round(k * A3 * len(mono) / SR))])


print("harmonics 1..6:", [round(level(k) / level(1), 3) for k in range(1, 7)])
assert abs(level(3) / level(1) - 1 / 3) < 0.05 and level(2) / level(1) < 0.01
