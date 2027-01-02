# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""
The recordings made for grains as preset files (v1.18.4): each .neonpreset holds the recording and
the settings that show what it is for, so loading one from the preset bar is all it takes. They are
the Granular settings granular_demo.py plays.

    python docs/demo/grain_presets.py path/to/NeonSynth.vst3 [out_folder]

The default folder is demos/samples/grains/presets/. A factory preset cannot do this: the bank is
compiled in and uses the built-in pad. Needs numpy, mido and pedalboard (the test requirements).
"""
import contextlib
import io
import re
import sys
import tempfile
from pathlib import Path

import pedalboard

from grain_sources import write_all
from granular_demo import PARTS
from render_machine_remembers import b64decode, load_sample, xml_unwrap
from render_presets import plugin_path

# name: (category, recording, which of its parts in granular_demo.PARTS, settings changed from it).
# The gains bring the sounds to the factory bank's level, on the keys the manual's recipe names.
PRESETS = {
    "Talking Machine Slow": ("FX", "talking-machine-C3", 1, {"output_gain_db": 0.0}),
    "Talking Machine Choir": ("Pad", "talking-machine-C3", 2, {"output_gain_db": -7.0, "release": 1.0}),
    "Drum Bar One Tempo": ("Percussion", "drum-bar-120-C4", 1, {"output_gain_db": 2.0}),
    "Rising Notes Cloud": ("Pad", "rising-notes-C4", 1, {"output_gain_db": 0.0, "grain_spray": 0.02, "release": 1.0}),
    "Struck Bell Held": ("Keys", "struck-bell-C4", 1, {"output_gain_db": 0.0}),
    "Struck Bell Backwards": ("FX", "struck-bell-C4", 2, {"output_gain_db": 6.0}),
    "Harmonic Ladder": ("Lead", "harmonic-ladder-C3", 1, {"output_gain_db": -3.0, "grain_position": 0.25}),
}


def preset_xml(vst: str, name: str, recording: Path) -> str:
    """A fresh plug-in with the recording and the settings, saved as the preset bar's SAVE would."""
    category, source, part, changes = PRESETS[name]
    plugin = pedalboard.load_plugin(vst)
    with contextlib.redirect_stdout(io.StringIO()):
        load_sample(plugin, recording)
    for key, value in {**PARTS[source][part][1], **changes}.items():
        setattr(plugin, key, value)
    outer, _ = xml_unwrap(plugin.raw_state)
    text, _ = xml_unwrap(b64decode(re.search(r"<IComponent>([^<]*)</IComponent>", outer)[1]))
    root = re.search(r"<(?![?!])[^>]*>", text)
    clean = re.sub(r'\s(?:preset|category|program)="[^"]*"', "", root[0])   # no host program: a file is not in the bank
    clean = re.sub(r"(/?>)$", rf' preset="{name}" category="{category}"\1', clean)
    return text[:root.start()] + clean + text[root.end():]


def main() -> int:
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    vst = plugin_path(sys.argv[1])
    out = Path(sys.argv[2] if len(sys.argv) > 2
               else Path(__file__).resolve().parents[2] / "demos" / "samples" / "grains" / "presets")
    out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as folder:
        files = {p.stem: p for p in write_all(pedalboard.load_plugin(vst), Path(folder))}
        for name, (_, source, _, _) in PRESETS.items():
            path = out / f"{name}.neonpreset"
            path.write_text(preset_xml(vst, name, files[source]), encoding="utf-8", newline="\n")
            print(f"  {path.name}  ({path.stat().st_size / 1e6:.2f} MB)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
