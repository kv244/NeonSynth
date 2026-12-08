#!/usr/bin/env python3
# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
"""Writes a Standalone settings file that opens NeonSynth in a given state, for the captures.

    python docs/figures/capture_state.py VST3 OUT.settings PAGE [name=value ...]

PAGE is the page shown (0 PLAY, 1 FEEDBACK, 2 FX, 3 GRAIN). Each name=value sets a parameter by
its pedalboard name (see the manual's parameter reference); @name=value sets an attribute of the
session's root element (sourceTab=1 shows the RING tab); stepN.attr=value sets an attribute of
step N of the pattern (step3.tie=1, step8.slide=1). Copy OUT.settings to
~/.config/NeonSynth.settings before starting the Standalone (see README.md, v1.16.5 captures).
"""
import re
import struct
import sys

import pedalboard

TABLE = ".ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+"


def juce_base64_decode(text):
    """JUCE's MemoryBlock::fromBase64Encoding: byte count, '.', six bits a character, LSB first."""
    size, body = text.split(".", 1)
    value = 0
    for i, c in enumerate(body):
        value |= TABLE.index(c) << (6 * i)
    return (value & ((1 << (8 * int(size))) - 1)).to_bytes(int(size), "little")


def juce_base64_encode(data):
    value = int.from_bytes(data, "little")
    return f"{len(data)}." + "".join(TABLE[(value >> (6 * i)) & 63] for i in range(((len(data) << 3) + 5) // 6))


def parse_value(parameter, value):
    """Switches take true/false or on/off; everything else goes to pedalboard as text, which
    strips a unit (-6dB), checks the range, and keeps choice labels such as CHORD 7 as labels."""
    if parameter.type is bool:
        switch = value.strip().lower()
        if switch in ("true", "on"):
            return True
        if switch in ("false", "off"):
            return False
        raise ValueError(f"{parameter.python_name}: expected true/false or on/off, got {value!r}")
    return value


def main():
    vst, out, page = sys.argv[1], sys.argv[2], sys.argv[3]
    plugin = pedalboard.load_plugin(vst)
    attrs, steps = {}, {}
    for item in sys.argv[4:]:
        name, value = item.split("=", 1)
        if name.startswith("@"):
            attrs[name[1:]] = value
        elif name.startswith("step"):
            number, attr = name[4:].split(".")
            steps.setdefault(int(number), {})[attr] = value
        else:
            setattr(plugin, name, parse_value(plugin.parameters[name], value))
    raw = bytes(plugin.raw_state)
    outer_magic, outer_size = struct.unpack("<II", raw[:8])
    if outer_magic != 0x21324356 or not 0 < outer_size <= len(raw) - 8:
        sys.exit("capture_state: expected a JUCE binary XML block from the VST3")
    host = raw[8:8 + outer_size].rstrip(b"\0").decode("utf-8")
    block = juce_base64_decode(re.search(r"<IComponent>([^<]+)</IComponent>", host).group(1))
    magic, size = struct.unpack("<II", block[:8])
    xml = block[8:8 + size].rstrip(b"\0").decode()
    extra = "".join(f' {a}="{v}"' for a, v in attrs.items())
    xml = xml.replace("<Parameters ", f'<Parameters page="{page}"{extra} ', 1)
    found = list(re.finditer(r"<Step [^>]*/>", xml))
    for number in sorted(steps, reverse=True):
        m = found[number - 1]
        tag = m.group(0)
        for attr, value in steps[number].items():
            tag = re.sub(rf' {attr}="[^"]*"', "", tag).replace("/>", f' {attr}="{value}"/>')
        xml = xml[:m.start()] + tag + xml[m.end():]
    body = xml.encode() + b"\0"
    state = juce_base64_encode(struct.pack("<II", magic, len(body)) + body)
    with open(out, "w", encoding="utf-8") as f:
        f.write('<?xml version="1.0" encoding="UTF-8"?>\n\n<PROPERTIES>\n'
                f'  <VALUE name="filterState" val="{state}"/>\n</PROPERTIES>\n')
    print("wrote", out)


if __name__ == "__main__":
    main()
