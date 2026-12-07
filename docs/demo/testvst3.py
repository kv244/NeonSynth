"""List every parameter that the installed NeonSynth VST3 exposes to a host.

    python docs/demo/testvst3.py

A quick check that the plug-in loads outside a DAW and shows the parameter names, ranges and
choice lists that scripts (pedalboard, docs/demo/kosmische_suite.py) can set. Needs pedalboard.
The path below is the Windows default install location; edit it for another machine.
"""
from pedalboard import load_plugin

# Replace with the full path to your .vst3 file or bundle
# plugin_path = r"C:\Program Files\Common Files\VST3\NeonSynth.vst3"  # Windows example
# plugin = load_plugin(plugin_path)
# Try the inner x86_64-win binary directly: pedalboard loaded the binary inside the bundle,
# where loading the bundle folder itself failed.
inner_path = r"C:\Program Files\Common Files\VST3\NeonSynth.vst3\Contents\x86_64-win\NeonSynth.vst3"
plugin = load_plugin(inner_path)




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
