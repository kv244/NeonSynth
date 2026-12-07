#!/usr/bin/env python3
# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
"""Writes a Standalone settings file that opens NeonSynth in a given state, for the captures.

    python docs/figures/capture_state.py VST3 OUT.settings PAGE [name=value ...]

PAGE is the page shown (0 PLAY, 1 FEEDBACK, 2 FX, 3 GRAIN). Each name=value sets a parameter by
its pedalboard name (see the manual's parameter reference); @name=value sets an attribute of the
session's root element (sourceTab=1 shows the RING tab); stepN.attr=value sets an attribute of
step N of the pattern (step3.tie=1, step8.slide=1). Copy OUT.settings to
~/.config/NeonSynth.settings before starting the Standalone (see README.md, edition 7.2).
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
            if value in ("true", "false"):
                value = value == "true"
            else:
                try:
                    value = float(value)
                except ValueError:
                    pass
            setattr(plugin, name, value)
    host = bytes(plugin.raw_state).decode()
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
