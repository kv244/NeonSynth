# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.

"""Helpers for the plug-in's saved state, used by the listings that edit it.

pedalboard hands over the VST3 state as <VST3PluginState><IComponent>base64</IComponent>,
and JUCE's VST3 wrapper adds its own data after the plug-in's. The plug-in's block is
JUCE's "binary XML" (magic, size, XML text) in JUCE's own base64, with the size in
front and a dot.
This is the code of docs/demo/make_demo.py and render_machine_remembers.py, in one place.
"""

import re
import struct
import tempfile
from pathlib import Path

import pedalboard.io

MAGIC = 0x21324356  # "VC2!", JUCE's copyXmlToBinary
ALPHABET = ".ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+"


def xml_unwrap(data):
    """JUCE binary XML -> (text, whatever follows it)."""
    magic, length = struct.unpack("<II", data[:8])
    assert magic == MAGIC, "not a JUCE binary XML block"
    return data[8 : 8 + length].rstrip(b"\0").decode("utf-8"), data[8 + length :]


def xml_wrap(text):
    data = text.encode("utf-8") + b"\0"
    return struct.pack("<II", MAGIC, len(data)) + data


def b64encode(data):
    """JUCE's base64, a little-endian bit stream, byte by byte (a sample is large)."""
    chars, accumulator, bits = [], 0, 0
    for byte in data:
        accumulator |= byte << bits
        bits += 8
        while bits >= 6:
            chars.append(ALPHABET[accumulator & 63])
            accumulator >>= 6
            bits -= 6
    if bits:
        chars.append(ALPHABET[accumulator & 63])
    return f"{len(data)}." + "".join(chars)


def b64decode(text):
    size, chars = text.split(".", 1)
    lookup = {c: i for i, c in enumerate(ALPHABET)}
    data, accumulator, bits = bytearray(), 0, 0
    for c in chars:
        accumulator |= lookup[c] << bits
        bits += 6
        while bits >= 8:
            data.append(accumulator & 255)
            accumulator >>= 8
            bits -= 8
    assert len(data) == int(size), "the size in front does not match the data"
    return bytes(data)


def edit_state(plugin, edit):
    """Runs edit(xml) -> xml on the plug-in's own XML and loads the result back."""
    outer, tail = xml_unwrap(plugin.raw_state)
    match = re.search(r"<IComponent>([^<]*)</IComponent>", outer)
    inner, private = xml_unwrap(b64decode(match.group(1)))
    component = b64encode(xml_wrap(edit(inner)) + private)
    plugin.raw_state = (
        xml_wrap(outer[: match.start(1)] + component + outer[match.end(1) :]) + tail
    )


def embedded_flac(path):
    """A WAV as 24-bit FLAC in JUCE's base64: how a session carries a sample."""
    with pedalboard.io.AudioFile(str(path)) as source:
        audio, rate, channels = (
            source.read(source.frames),
            source.samplerate,
            source.num_channels,
        )
    with tempfile.TemporaryDirectory() as folder:
        flac = Path(folder) / "sample.flac"
        with pedalboard.io.AudioFile(
            str(flac), "w", rate, channels, bit_depth=24
        ) as target:
            target.write(audio)
        return b64encode(flac.read_bytes())
