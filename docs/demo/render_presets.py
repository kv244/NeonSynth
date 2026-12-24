# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""
Every factory preset, heard: one short clip per preset through the NeonSynth VST3 (v1.17.2).

Each preset gets a phrase that suits its category, so the clip sounds the way the preset is
meant to be played:

  Pad          two held chords (Cmaj7, then Am7), with a channel-pressure swell on each
  Keys         a I - vi - IV - V progression of triads
  Lead         a short melody, the velocity rising and falling
  Bass         a two-bar bassline around C2
  Percussion   eight hits on C3 (or the drum's own key, DRUM_KEYS), accented on the beat
  FX           three long notes, C3, G3 and C4 (a one-shot effect fires three times)
  Sequence     the preset's own pattern for four bars of its TEMPO, on the internal clock
               (SYNC off: a render has no running host transport); Replace and Transpose
               patterns get a held C4, the key that leaves them untransposed

A preset with CHORD set plays one finger at a time (C, A, F, G), since CHORD adds the rest.
An arpeggiator preset (ARP on, v1.18.3) holds the keys its description names (ARP_KEYS), two
bars at its TEMPO for each set.
The pressure swell only changes presets that route aftertouch; the others ignore it.

    python docs/demo/render_presets.py path/to/NeonSynth.vst3 [out_folder] [--only NAME ...] [--mp3]

Writes one file per preset, named by its number and name ("061-major-key-progression.wav"),
24-bit WAV, or 128 kbps MP3 with --mp3. --only renders the named presets alone. Each clip is
normalised to -1 dBFS, so the clips are equally loud side by side (the bank's own levels are
in the manual). Needs the Python test requirements (numpy, mido, pedalboard).
"""
import re
import sys
import time
from pathlib import Path

import mido
import numpy as np
import pedalboard
from pedalboard.io import AudioFile

SR = 48000
BPM = 100.0
BEAT = 60.0 / BPM
TAIL = 3.0     # after the phrase: releases, echoes and reverbs ring out
LONG_TAIL = 4.5   # pads and FX: long releases and big rooms
FADE = 0.25    # a short fade at the very end, so nothing still sounding is cut


def plugin_path(vst: str) -> str:
    """The bundle, or on Windows the DLL inside it (as tests/run_demos.py loads it)."""
    path = Path(vst).resolve()
    inner = path / "Contents" / "x86_64-win" / path.name
    return str(inner if sys.platform == "win32" and inner.is_file() else path)


def slug(name: str) -> str:
    return re.sub(r"[^a-z0-9]+", "-", name.lower()).strip("-")


def set_program(plugin, name: str) -> None:
    """Chooses a factory preset and waits until it has loaded (see chord_demo.py)."""
    def snapshot() -> tuple:
        return tuple(p.raw_value for p in plugin.parameters.values())

    before = snapshot()
    plugin.program = name
    previous, steady = None, 0
    for _ in range(60):
        time.sleep(0.05)
        now = snapshot()
        steady = steady + 1 if now == previous and now != before else 0
        if steady >= 2:
            return
        previous = now
    raise RuntimeError(f"preset {name!r} did not finish loading within 3 s")


def load(plugin, names: list, name: str) -> None:
    """Loads a preset from a clean state: a different program first, so the load is always seen
    (choosing the program already loaded changes nothing, and set_program would wait for it)."""
    current = str(plugin.program)
    other = next(n for n in names[:3] if n not in (name, current))
    set_program(plugin, other)
    set_program(plugin, name)


def play(plugin, events: list, seconds: float) -> np.ndarray:
    """One render from a clean state, the same on every run.

    A reset render with the pattern running is not: the first samples differ from one process to
    the next, so a running pattern is switched off for the reset and started from step 1 by the
    render itself, which then does not reset again.
    """
    running = bool(plugin.sequencer_on)
    if running:
        plugin.sequencer_on = False
        plugin([], duration=0.01, sample_rate=SR, num_channels=2, reset=True)
        plugin.sequencer_on = True
    return plugin(events, duration=seconds, sample_rate=SR, num_channels=2, reset=not running)


def note(n: int, on: float, off: float, velocity: int = 100) -> list:
    return [mido.Message("note_on", note=n, velocity=velocity, time=on),
            mido.Message("note_off", note=n, velocity=0, time=off)]


def swell(start: float, length: float, steps: int = 24) -> list:
    """Channel pressure rising 0 -> 110 over `length` seconds."""
    return [mido.Message("aftertouch", value=int(110 * i / (steps - 1)), time=start + length * i / steps)
            for i in range(steps)]


def phrase(category: str, chord: bool, name: str = "") -> tuple:
    """(MIDI events, seconds they last) for a preset of this category."""
    events = []
    if chord:   # one finger at a time: CHORD builds the chord on each key
        for i, root in enumerate([48, 45, 41, 43]):
            events += note(root, i * 4 * BEAT, i * 4 * BEAT + 3.6 * BEAT, 100)
            if category == "Pad":   # pads swell under pressure, as in the chord phrase below
                events += swell(i * 4 * BEAT, 3 * BEAT)
        return events, 16 * BEAT
    if category == "Pad":
        for i, chord_notes in enumerate([[48, 52, 55, 59], [45, 52, 55, 60]]):
            t0 = i * 8 * BEAT
            for n in chord_notes:
                events += note(n, t0, t0 + 7.5 * BEAT, 90)
            events += swell(t0, 4 * BEAT)
        return events, 16 * BEAT
    if category == "Keys":
        for i, triad in enumerate([[48, 52, 55], [45, 48, 52], [41, 45, 48], [43, 47, 50]]):
            for n in triad:
                events += note(n, i * 2 * BEAT, i * 2 * BEAT + 1.8 * BEAT, 95)
        return events, 8 * BEAT
    if category == "Lead":
        melody = [60, 62, 64, 67, 69, 67, 64, 62, 60, 64, 67, 72]
        for i, n in enumerate(melody):
            velocity = 70 + int(50 * np.sin(np.pi * i / (len(melody) - 1)))
            events += note(n, i * 0.5 * BEAT, i * 0.5 * BEAT + (1.4 if i == len(melody) - 1 else 0.45) * BEAT, velocity)
        return events, 7 * BEAT
    if category == "Bass":
        line = [36, 36, 48, 36, 43, 46, 36, 34] * 2
        for i, n in enumerate(line):
            events += note(n, i * 0.5 * BEAT, i * 0.5 * BEAT + 0.4 * BEAT, 120 if i % 4 == 0 else 85)
        return events, 8 * BEAT
    if category == "Percussion":
        for i in range(8):
            events += note(DRUM_KEYS.get(name, 48), i * BEAT * 0.5, i * BEAT * 0.5 + 0.2 * BEAT, 127 if i % 2 == 0 else 80)
        return events, 4 * BEAT
    for i, n in enumerate([48, 55, 60]):   # FX and anything else: three long notes, C3 G3 C4
        events += note(n, i * 2 * BEAT, i * 2 * BEAT + 1.8 * BEAT, 100)
    return events, 6 * BEAT


# Percussion presets whose drum is not at C3, where the others are hit.
DRUM_KEYS = {"Beater Kick": 36}

# The keys held for each arpeggiator preset, one list per two bars, in the order pressed.
ARP_KEYS = {
    "Broken Chord Pad": [[48, 52, 55], [45, 48, 52]],
    "One-Finger Min7 Arp": [[45], [48]],
    "Sliding Acid Arp": [[36, 43, 39], [36, 43, 39, 46]],
    "Random Bell Arp": [[60, 64, 67], [57, 60, 64]],
    "Falling Glass Arp": [[48, 52, 55], [48]],
    "Rolling Octave Bass": [[40], [40, 47, 52]],
    "Four-Octave Climber": [[36], [36, 40, 43]],
    "Fold Ladder": [[48, 52, 55], [45, 48, 52]],
    "Tuned Tick Arp": [[48, 52, 55], [45, 50, 53]],
    "Arp Cathedral": [[48], [53]],
    "Grain Arp Storm": [[48, 52, 55], [45, 48, 52]],
    "Arp Feedback Engine": [[36, 43, 39], [34, 41, 38]],
}


def arp_phrase(name: str, tempo: float) -> tuple:
    """(MIDI events, seconds they last): each set of keys held for two bars."""
    events, length = [], 2 * 4 * 60.0 / tempo
    sets = ARP_KEYS.get(name, [[48, 52, 55], [45, 48, 52]])
    for i, keys in enumerate(sets):
        for order, key in enumerate(keys):   # 10 ms apart, so As played has an order
            events += note(key, i * length + 0.01 * order, (i + 1) * length - 0.02, 100)
    return sorted(events, key=lambda m: m.time), len(sets) * length


def render(plugin, category: str, name: str = "") -> np.ndarray:
    fade = np.cos(np.linspace(0.0, np.pi / 2, int(FADE * SR))) ** 2
    if bool(plugin.sequencer_on):
        plugin.sequencer_sync = False
        seconds = 4 * 4 * 60.0 / float(plugin.sequencer_tempo)
        held = [] if str(plugin.sequencer_mode) == "Layer" else note(60, 0.0, seconds - 0.01, 100)
        audio = play(plugin, held, seconds)
        plugin.sequencer_on = False   # the pattern stops; its last step releases in the tail
    elif str(plugin.arp) != "Off":
        events, seconds = arp_phrase(name, float(plugin.sequencer_tempo))
        audio = play(plugin, events, seconds)
    else:
        events, seconds = phrase(category, str(plugin.chord) != "Off", name)
        audio = plugin(events, duration=seconds, sample_rate=SR, num_channels=2, reset=True)
    tail = plugin([], duration=LONG_TAIL if category in ("Pad", "FX") else TAIL, sample_rate=SR, num_channels=2, reset=False)
    audio = np.concatenate([audio, tail], axis=1)
    level = np.max(np.abs(audio), axis=0)
    loud = np.nonzero(level > np.max(level) * 10 ** (-60 / 20))[0]
    if loud.size:   # drop the silence after the sound has died away (-60 dB), keeping 0.3 s
        audio = audio[:, :min(audio.shape[1], loud[-1] + int(0.3 * SR) + fade.size)]
    audio[:, -fade.size:] *= fade
    peak = float(np.max(np.abs(audio)))
    if peak > 0.0:
        audio *= 10 ** (-1.0 / 20) / peak
    return audio


def categories() -> dict:
    """Preset name -> category, read from src/state/FactoryPresets.h (the plugin does not report it)."""
    source = Path(__file__).resolve().parents[2] / "src" / "state" / "FactoryPresets.h"
    found = re.findall(r'\{\s*"([^"]+)",\s*"([A-Za-z]+)",\s*"', source.read_text(encoding="utf-8"))
    return dict(found)


def main() -> int:
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if not args:
        print(__doc__)
        return 2
    only = []
    if "--only" in sys.argv:
        start = sys.argv.index("--only") + 1
        only = [a for a in sys.argv[start:] if not a.startswith("--")]
        args = [a for a in args if a not in only]
    out = Path(args[1] if len(args) > 1 else Path(__file__).resolve().parent / "presets")
    out.mkdir(parents=True, exist_ok=True)
    extension = ".mp3" if "--mp3" in sys.argv else ".wav"
    kinds = categories()

    plugin = pedalboard.load_plugin(plugin_path(args[0]))
    names = list(plugin.parameters["program"].valid_values)
    missing = [n for n in only if n not in names]
    if missing:
        print(f"no preset named {missing}", file=sys.stderr)
        return 1
    for number, name in enumerate(names, start=1):
        if only and name not in only:
            continue
        load(plugin, names, name)
        audio = render(plugin, kinds.get(name, "FX"), name)
        path = out / f"{number:03d}-{slug(name)}{extension}"
        options = {"quality": "128K"} if extension == ".mp3" else {"bit_depth": 24}
        with AudioFile(str(path), "w", SR, 2, **options) as f:
            f.write(audio)
        print(f"  {path.name}  ({audio.shape[1] / SR:.1f} s, {kinds.get(name, '?')})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
