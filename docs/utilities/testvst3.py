"""List every parameter that the installed NeonSynth VST3 exposes to a host.

    python docs/utilities/testvst3.py [path/to/NeonSynth.vst3]

A quick check that the plug-in loads outside a DAW and shows the parameter names, ranges and
choice lists that scripts (pedalboard, docs/demo/kosmische_suite.py) can set. Needs pedalboard.
With no argument it uses the Windows default install location below.
"""
import os
import sys

from pedalboard import load_plugin

# Default: the inner x86_64-win binary of the installed bundle. pedalboard loads the binary inside
# the bundle; loading the bundle folder itself failed on Windows.
DEFAULT_PATH = r"C:\Program Files\Common Files\VST3\NeonSynth.vst3\Contents\x86_64-win\NeonSynth.vst3"

# Optional first argument: path to a .vst3 file or bundle. A Windows bundle folder is replaced by the
# binary inside it, as docs/demo/make_demo.py does.
plugin_path = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_PATH
inner = os.path.join(plugin_path, "Contents", "x86_64-win", os.path.basename(os.path.normpath(plugin_path)))
if sys.platform == "win32" and os.path.isfile(inner):
    plugin_path = inner
try:
    plugin = load_plugin(plugin_path)
except (ImportError, OSError, ValueError) as e:    # pedalboard raises ImportError for a bad plug-in file
    raise SystemExit(f"Could not load {plugin_path}: {e}")

print(f"Loaded: {plugin.name} ({len(plugin.parameters)} parameters)\n")

# parameters maps each parameter name to an object. raw_value is the 0..1 value the host stores;
# string_value is the text the plug-in shows; min_value and max_value are in the parameter's own units;
# valid_values is the list of allowed settings for a choice parameter and is empty for a continuous one.
for name, param in plugin.parameters.items():
    print(f"Name: {name}")
    print(f"  Current/Default Value : {param.raw_value} (Display: {param.string_value})")
    print(f"  Range (min -> max)    : {param.min_value} -> {param.max_value}")
    if param.valid_values:
        print(f"  Valid Discrete Values : {param.valid_values}")
    print("-" * 40)
