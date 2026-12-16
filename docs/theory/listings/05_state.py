# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.

"""Saves a session, changes the sound, restores it, and writes a pattern into it.

python 05_state.py path/to/NeonSynth.vst3 [out_folder]
"""

import re
import sys
import tempfile
from pathlib import Path

import mido
import numpy as np
import pedalboard

from neonstate import edit_state

SR = 48000
out = Path(sys.argv[2] if len(sys.argv) > 2 else tempfile.mkdtemp())


def hold(plugin, key=57, seconds=1.0):
    messages = [
        mido.Message("note_on", note=key, velocity=100, time=0.0),
        mido.Message("note_off", note=key, time=seconds),
    ]
    return plugin.process(messages, seconds + 0.5, SR, reset=True)


plugin = pedalboard.load_plugin(sys.argv[1])
plugin.waveform = "Square"
plugin.cutoff = 900.0
plugin.echo_mix = 20.0
before = hold(plugin)

saved = plugin.raw_state  # bytes: the whole session, as a host would save it
(out / "session.bin").write_bytes(saved)

plugin.waveform = "Sine"  # change the sound ...
plugin.cutoff = 5000.0
plugin.echo_mix = 0.0
assert not np.allclose(hold(plugin), before)

plugin.raw_state = (out / "session.bin").read_bytes()  # ... and bring it back
assert plugin.waveform == "Square" and abs(plugin.cutoff - 900.0) < 9.0
assert np.allclose(hold(plugin), before, atol=1e-6), (
    "the restored session sounds different"
)
print("restored:", plugin.waveform, round(plugin.cutoff), "Hz, echo", plugin.echo_mix)

# What is not a parameter lives in the state's XML: the pattern, CHOP's depths, the
# harmonics and the sample. A pattern is sixteen <Step on note velocity [tie] [slide]/>.
steps = [(48, 110, ""), (48, 70, ""), (60, 100, "slide"), (55, 90, "")] * 4
pattern = (
    "<Pattern>"
    + "".join(
        f'<Step on="1" note="{note}" velocity="{velocity}"'
        + (f' {mark}="1"' if mark else "")
        + "/>"
        for note, velocity, mark in steps
    )
    + "</Pattern>"
)


def put_pattern(xml):
    changed, count = re.subn(
        r"<Pattern>.*?</Pattern>|<Pattern/>", pattern, xml, flags=re.S
    )
    assert count == 1, "no pattern in the state"
    return changed


edit_state(plugin, put_pattern)
plugin.sequencer_sync = False  # no host transport in a render: use the internal clock
plugin.sequencer_tempo = 120.0
plugin.sequencer_on = True
audio = plugin.process([], 3.0, SR, reset=True)
assert abs(audio).max() > 0.01, "the pattern did not play"
print("the sequencer played its pattern: peak", float(abs(audio).max()))
