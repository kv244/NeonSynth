# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.

"""Loads the NeonSynth VST3 with pedalboard and looks at it.

python 01_load.py path/to/NeonSynth.vst3
"""

import sys

import pedalboard

plugin = pedalboard.load_plugin(sys.argv[1])
print(plugin.name, "with", len(plugin.parameters), "parameters")
print("the first five:", list(plugin.parameters)[:5])
print("source is", plugin.source, "and cutoff is", plugin.cutoff, "Hz")
programs = plugin.parameters["program"].valid_values
print(len(programs), "factory presets; the first is", programs[0])
assert plugin.is_instrument and len(plugin.parameters) >= 105
