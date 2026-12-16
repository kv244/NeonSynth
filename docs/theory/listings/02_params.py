# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.

"""Sets parameters by name, and checks the names against tests/parameter-layout.txt.

python 02_params.py path/to/NeonSynth.vst3
"""

import re
import sys
from pathlib import Path

import mido
import numpy as np
import pedalboard

SR = 48000


def set_params(plugin, **values):
    """Like setattr, but an unknown name is an error, not a silent no-op."""
    for name, value in values.items():
        plugin.parameters[name]  # KeyError if there is no such parameter
        setattr(plugin, name, value)


def note(plugin, key=57, seconds=1.0):
    on = mido.Message("note_on", note=key, velocity=100, time=0.0)
    off = mido.Message("note_off", note=key, time=seconds)
    return plugin.process([on, off], seconds + 0.5, SR, reset=True)


plugin = pedalboard.load_plugin(sys.argv[1])
set_params(
    plugin,
    waveform="Sawtooth",
    filter_enabled=True,
    cutoff=300.0,
    filter_resonance=20.0,
)
dark = note(plugin)
set_params(plugin, cutoff=6000.0)
bright = note(plugin)
print("peak", abs(dark).max(), "then", abs(bright).max())
assert abs(bright).max() > 0.01 and not np.array_equal(dark, bright)

try:
    set_params(plugin, cutof=300.0)
except KeyError as error:
    print("a misspelt name is caught:", error)
else:
    raise SystemExit("cutof was accepted")

# The reference list is append-only: every name in it must still be there, in place.
# pedalboard's name for a parameter: its display name and unit, lower case, with _.
layout = Path(__file__).resolve().parents[3] / "tests" / "parameter-layout.txt"
names = list(plugin.parameters)
for index, line in enumerate(layout.read_text(encoding="utf-8").splitlines()):
    shown = re.match(r'\d+ \w+ v\d+ "([^"]*)"', line).group(1)
    unit = re.search(r'label "([^"]*)"', line)
    expected = re.sub(
        r"[^a-z0-9]+", "_", f"{shown} {unit.group(1) if unit else ''}".lower()
    ).strip("_")
    assert names[index] == expected, f"line {index}: {names[index]} is not {expected}"
print("all", index + 1, "reference parameters are where the list puts them")
