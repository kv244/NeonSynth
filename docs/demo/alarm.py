# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""
A 24-second phone alarm, every sound NeonSynth: it starts as a sine wave and gets harder to ignore.

    python docs/demo/alarm.py path/to/NeonSynth.vst3 [out.wav] [--stems FOLDER]

Twelve bars at 120 BPM in E minor, exactly 24.000 s (an iPhone ringtone may last 30 s), so a phone
that repeats it stays in time. The same four beeps return in every bar; what changes is the wave:

  bars 1-2    a pure sine, one harmonic, over a soft grain cloud
  bars 3-4    the FM index opens: the beep gains overtones and becomes a bell; the comb arpeggio enters
  bars 5-6    the wavefolder opens too; kick and bass
  bars 7-10   twice as many beeps, chords from one key, snaps, hats, and a siren: the LFO on PITCH
  bars 11-12  everything, then a last hit at 23.0 s that rings out before the alarm starts again

  beep     one sine voice: FM INDEX, FOLD MIX and the ring modulator follow the clock
  cloud    the plain beep of a first pass, loaded back into NeonSynth as grains
  pluck    a 1/16 arpeggio through a comb tuned to each note
  stabs    CHORD builds each chord from one key
  siren    a square wave through the band-pass, its pitch swung by the LFO, faster and faster
  bass, kick, snap, hat   as in ringtone.py, with parts of their own

A phone speaker plays little below about 400 Hz, so the beeps sit near 1.3 and 2 kHz.
Only a gain per part, a level curve over the whole piece, a short fade at the end and peak
normalisation touch the audio. Needs numpy, mido and pedalboard (the test requirements).
"""
import argparse
import sys
import tempfile
from pathlib import Path

import numpy as np

from make_demo import plugin_path
from ringtone import HALO, PARTS as RING, SR, STEP16, line, ramp, render, write

BAR = 16                          # 1/16 steps
BARS = 12
LENGTH = BARS * BAR * STEP16      # 24 s
LAST = 184                        # the 1/16 the last hit falls on: 23.0 s
FADE = 0.12
ROOTS = [52, 48, 55, 50]          # Em, C, G, D: one chord a bar
TYPES = ["Minor 7", "Major 7", "Add 9", "Add 9"]
TONES = [(64, 67, 71, 74), (60, 64, 67, 71), (62, 67, 71, 74), (62, 66, 69, 76)]
TOPS = [(88, 95), (88, 91), (86, 95), (86, 93)]   # the two notes of each bar's beeps


def steps(first, last):
    """(step, chord index) of every 1/16 from bar `first` up to bar `last`, before the last hit."""
    return [(s, s // BAR % 4) for s in range(first * BAR, last * BAR) if s < LAST]


def beep_line():
    out = []
    for bar in range(BARS):
        low, high = TOPS[bar % 4]
        calls = (0, 2, 4, 6) if bar < 6 else (0, 2, 4, 6, 8, 10, 12, 14)
        for i, step in enumerate(calls):
            if bar * BAR + step < LAST:
                note = high if i % 4 == 3 or (bar >= 6 and i % 4 == 1) else low
                out.append((bar * BAR + step, note, 1.3, 84 + 3 * bar if i % 4 else 94 + 3 * bar))
    return out + [(LAST, n, 4, 120) for n in (76, 83, 88)]


def hits(bars, pattern, note):
    """(step, note, length, velocity) for a drum pattern of (step in the bar, velocity)."""
    return [(b * BAR + s, note, 1, v) for b in bars for s, v in pattern if b * BAR + s < LAST]


BEEP = dict(RING["bell"][1], fm_index=0.0, fm_velocity=0.0, ring_mix=0.0, pitch_env_amount=0.0, decay=0.6,
            sustain=0.25, release=0.12, character_mix=0.0, fold_drive=3.0, fold_mix=0.0, echo_time=375.0,
            echo_feedback=22.0, echo_mix=12.0, reverb_mix=14.0)

PARTS = {
    "beep": (1.0, BEEP, line(beep_line()), lambda t: dict(
        fm_index=0.0 if t < 3.9 else ramp(t, 4, 14, 0.2, 2.2), fold_mix=min(45.0, max(0.0, (t - 8) * 5)),
        ring_mix=min(18.0, max(0.0, (t - 12) * 3)), pitch_env_amount=min(7.0, max(0.0, t - 4)))),
    "pluck": (0.55, RING["pluck"][1], line(
        [(s, TONES[c][(0, 2, 1, 3)[s % 4]] + (12 if s % 8 == 7 else 0), 1, 108 if s % 4 == 0 else 78)
         for s, c in steps(2, BARS)] + [(LAST, 76, 2, 112)]),
        lambda t: dict(feedback_delay=ramp(t, 4, 23, 30.0, 88.0), cutoff=ramp(t, 4, 23, 1000.0, 4800.0))),
    "stabs": (0.75, RING["stabs"][1], line(
        [(b * BAR + s, ROOTS[b % 4] + 12, n, v) for b in range(6, BARS)
         for s, n, v in ((0, 2, 112), (3, 1, 82), (6, 1, 95), (11, 1, 88), (14, 1, 100)) if b * BAR + s < LAST]
        + [(LAST, 64, 5, 120)]),
        # The type changes one chunk before the bar that needs it.
        lambda t: dict(chord="Minor 7" if t > 22.9 else TYPES[int((t + 0.02) / 2) % 4])),
    "siren": (0.30, dict(
        waveform="Square", voices=1, lfo_shape="Triangle", lfo_sync=False, lfo_rate=2.0, lfo_pitch=5.0,
        filter_mode="Band-pass", cutoff=1500.0, filter_resonance=40.0, attack=0.8, decay=0.2, sustain=1.0,
        release=0.15, stereo_width=0.6, echo_sync=False, echo_time=188.0, echo_mix=15.0, reverb_mix=20.0),
        line([(8 * BAR, 76, 31, 90), (10 * BAR, 83, 23, 115)]),
        lambda t: dict(lfo_rate=ramp(t, 16, 23, 2.0, 9.0), cutoff=ramp(t, 16, 23, 900.0, 3200.0))),
    "bass": (0.36, RING["bass"][1], line(
        [(b * BAR + s, ROOTS[b % 4] - 12 + up, n, v) for b in range(4, BARS)
         for s, up, n, v in ((0, 0, 2, 115), (3, 0, 2, 90), (6, 12, 1, 100), (8, 0, 2, 112), (11, 0, 2, 90),
                             (14, 12, 1, 104)) if b * BAR + s < LAST] + [(LAST, 40, 5, 120)]), None),
    "kick": (0.42, RING["kick"][1], line(
        hits((4, 5), ((0, 110), (8, 110)), 36)
        + hits(range(6, BARS), ((0, 120), (4, 116), (8, 120), (12, 116)), 36) + [(LAST, 36, 1, 120)]), None),
    "snap": (0.50, RING["snap"][1], line(
        hits(range(6, BARS), ((4, 112), (12, 112)), 72)
        + [(s, 72, 1, 70 + 7 * (s - 176)) for s in range(176, LAST)]), None),
    "hat": (0.30, RING["hat"][1], line([(s, 96, 1, 100 if s % 4 == 2 else 55) for s, _ in steps(6, BARS)]), None),
}
CLOUD = (0.40, dict(HALO[1], cutoff=300.0, grain_size=220.0, attack=0.6, release=0.8, grain_position=0.3),
         line([(0, 60, 62, 80), (0, 67, 62, 60), (64, 60, 62, 70), (64, 55, 62, 60), (LAST, 60, 6, 110)]),
         lambda t: dict(grain_position=0.1 + 0.6 * (t % 8) / 8))


def level(t):
    """The whole piece: 11 dB down at first, full from bar 7 on."""
    return np.interp(t, [0, 4, 8, 12], 10 ** (np.array([-11, -7, -3.5, 0]) / 20))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("vst")
    parser.add_argument("out", nargs="?", type=Path, default=Path(__file__).with_name("alarm.wav"))
    parser.add_argument("--stems", type=Path, help="also write each part, at its level in the mix")
    args = parser.parse_args()
    vst = plugin_path(args.vst)
    stems = {name: render(vst, params, messages, auto, length=LENGTH)
             for name, (_, params, messages, auto) in PARTS.items()}
    with tempfile.TemporaryDirectory() as folder:
        plain = Path(folder) / "beep.wav"
        beep = render(vst, BEEP, line([(0, 76, 12, 100), (4, 83, 12, 80)]), None, length=3.0)
        write(plain, beep * 0.9 / np.abs(beep).max())
        stems["cloud"] = render(vst, CLOUD[1], CLOUD[2], CLOUD[3], plain, length=LENGTH)
    # Each part is set by its peak, so a gain means the same whatever the patch's own level is.
    gains = {name: part[0] for name, part in PARTS.items()} | {"cloud": CLOUD[0]}
    shape = level(np.arange(stems["beep"].shape[1]) / SR)
    tail = int(FADE * SR)
    shape[-tail:] *= np.cos(np.linspace(0, np.pi / 2, tail)) ** 2
    stems = {name: audio * gains[name] / np.abs(audio).max() * shape for name, audio in stems.items()}
    mix = sum(stems.values())
    scale = 10 ** (-1 / 20) / np.abs(mix).max()
    write(args.out, mix * scale)
    if args.stems:
        args.stems.mkdir(parents=True, exist_ok=True)
        for name, audio in stems.items():
            write(args.stems / f"{name}.wav", audio * scale)
    print(f"{args.out}: {mix.shape[1] / SR:.3f} s, {len(stems)} parts")
    return 0


if __name__ == "__main__":
    sys.exit(main())
