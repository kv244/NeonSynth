# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""
A four-second ringtone, every sound NeonSynth: nine parts, one VST3 instance each, in two passes.

    python docs/demo/ringtone.py path/to/NeonSynth.vst3 [out.wav] [--stems FOLDER]

Two bars at 120 BPM in D major (Gmaj9, A6, Bm7, then D on the last hit), exactly 4.000 s, so a
phone that repeats it stays in time. The last hit is at 2.75 s and rings into silence.

  Pass 1
   bell     the hook: FM whose index follows velocity, a tracked RING modulator, a PITCH envelope chirp
            on every note, Glass Harmonic CHARACTER, ping-pong echo and reverb
   answer   the hook an octave down on a comb-CHOPped saw with per-voice FEEDBACK, a soft double
   pluck    a 1/16 arpeggio through a comb tuned to each note, its FEEDBACK DELAY and the band-pass rising to the last hit
   stabs    CHORD builds each chord from one key; filter envelope, chorus, folding on accents
   bass     mono LEGATO with GLIDE, folded so that a phone's small speaker still plays its harmonics
   kick, snap, hat   a pitch-envelope sine, and NOISE through the band-pass and high-pass filters
  Pass 2
   halo     the bell of pass 1, loaded back into NeonSynth and played by the Granular source: a
            spread cloud of the ringtone's own hook that blooms behind the last hit

A phone speaker plays little below about 400 Hz, so the tune sits between 0.7 and 4 kHz.
Only a gain per part, a 0.35 s fade at the end and peak normalisation touch the audio.
Needs numpy, mido and pedalboard (the test requirements).
"""
import argparse
import sys
import tempfile
from pathlib import Path

import numpy as np
import pedalboard
from pedalboard.io import AudioFile

from make_demo import notes, plugin_path
from render_machine_remembers import load_sample

SR = 48000
STEP16 = 0.125                    # a 1/16 at 120 BPM
LENGTH = 32 * STEP16              # two bars
CHUNK = 0.0125                    # seconds between automation updates
LAST = 22                         # the 1/16 the last hit falls on
FADE = 0.35

# (1/16 step, note, length in steps, velocity)
HOOK = [(0, 78, 2, 112), (2, 81, 1, 84), (3, 86, 3, 118), (6, 88, 2, 96),
        (8, 85, 2, 110), (10, 88, 1, 84), (11, 93, 3, 122), (14, 90, 2, 98),
        (16, 90, 2, 114), (18, 88, 1, 86), (19, 86, 3, 108),
        (LAST, 81, 4, 96), (LAST, 86, 4, 104), (LAST, 90, 4, 118)]
CHORDS = [(0, [67, 71, 74, 78]), (8, [69, 73, 76, 78]), (16, [71, 74, 78, 81])]   # Gmaj7, A6, Bm7


def line(events):
    """(step, note, length, velocity) -> (note, on, off, velocity) in seconds, for notes()."""
    return notes([(n, s * STEP16, (s + length) * STEP16 - 0.008, v) for s, n, length, v in events])


def ramp(t, start, end, low, high):
    """An exponential sweep between two times."""
    return low * (high / low) ** min(1.0, max(0.0, (t - start) / (end - start)))


def pluck_line():
    order, out = [0, 2, 1, 3, 2, 0, 3, 1], []
    for start, tones in CHORDS:
        for i in range(8 if start < 16 else LAST - 16):
            out.append((start + i, tones[order[i]] + (12 if i % 4 == 3 else 0), 1, 112 if i % 4 == 0 else 74 + 8 * (i % 3)))
    return out + [(LAST, 74, 2, 110)]


# name: (gain, parameters, messages, automation)
PARTS = {
    "bell": (1.0, dict(
        waveform="Sine", fm_index=0.3, fm_velocity=0.9, ring_ratio=3.0, ring_track=True, ring_mix=12.0,
        pitch_env_amount=7.0, pitch_env_decay=16.0, attack=0.001, decay=0.75, sustain=0.0, release=0.5,
        filter_enabled=False, amp_velocity=60.0, stereo_width=0.7, character="Glass Harmonic", character_mix=10.0,
        echo_sync=False, echo_time=375.0, echo_feedback=28.0, echo_tone=5000.0, echo_ping_pong=True, echo_mix=16.0,
        reverb_size=45.0, reverb_damping=35.0, reverb_mix=16.0), line(HOOK), None),
    "answer": (0.48, dict(
        waveform="Sawtooth", chop_comb=3, chop_overtone=70.0, feedback_fold=22.0, fold_drive=2.5, fold_mix=25.0,
        filter_mode="Low-pass", cutoff=1700.0, filter_resonance=28.0, filter_env_amount=2.0, filter_decay=0.18,
        filter_sustain=0.1, attack=0.003, decay=0.3, sustain=0.35, release=0.25, stereo_width=0.9,
        chorus_rate=0.7, chorus_depth=45.0, chorus_mix=35.0, reverb_mix=10.0),
        line([(s, n - 12, length, v) for s, n, length, v in HOOK]), None),
    "pluck": (0.62, dict(
        waveform="Sawtooth", feedback_tune=1.0, filter_mode="Band-pass", cutoff=2200.0,
        filter_resonance=35.0, filter_velocity=1.0, attack=0.001, decay=0.11, sustain=0.0, release=0.12,
        stereo_width=1.0, echo_sync=False, echo_time=188.0, echo_feedback=30.0, echo_ping_pong=True, echo_mix=22.0,
        reverb_mix=8.0), line(pluck_line()),
        lambda t: dict(feedback_delay=ramp(t, 0, 2.75, 30.0, 85.0), cutoff=ramp(t, 0, 2.75, 1500.0, 4200.0))),
    "stabs": (0.85, dict(
        waveform="Sawtooth", chord="Major 7", fold_velocity=3.0, fold_mix=20.0, cutoff=750.0,
        filter_resonance=22.0, filter_env_amount=2.6, filter_decay=0.16, filter_sustain=0.15, attack=0.002,
        decay=0.25, sustain=0.3, release=0.35, stereo_width=1.0, chorus_rate=0.5, chorus_depth=60.0, chorus_mix=45.0,
        reverb_size=55.0, reverb_mix=20.0),
        line([(0, 55, 2, 108), (3, 55, 1, 78), (6, 55, 1, 90), (8, 57, 2, 108), (11, 57, 1, 78), (14, 57, 1, 90),
              (16, 59, 2, 108), (19, 59, 1, 88), (LAST, 62, 5, 118)]),
        # The type changes one chunk before the stab that needs it.
        lambda t: dict(chord="Major 7" if t < 0.9 else "Major triad" if t < 1.9 else "Minor 7" if t < 2.6 else "Add 9")),
    "bass": (0.36, dict(
        waveform="Sawtooth", voices=1, legato=True, glide=35.0, fold_drive=2.0, fold_mix=25.0, fold_velocity=1.0,
        cutoff=800.0, filter_env_amount=1.5, filter_decay=0.15, filter_sustain=0.2, attack=0.002, decay=0.2,
        sustain=0.6, release=0.1, stereo_width=0.0),
        line([(0, 43, 2, 115), (3, 43, 2, 90), (6, 55, 1, 100), (7, 43, 1, 80), (8, 45, 2, 115), (11, 45, 2, 90),
              (14, 57, 1, 100), (15, 45, 1, 80), (16, 47, 2, 115), (19, 45, 2, 100), (LAST, 38, 5, 120)]), None),
    "kick": (0.42, dict(
        waveform="Sine", voices=1, pitch_env_amount=36.0, pitch_env_decay=45.0, fold_drive=2.0, fold_mix=20.0,
        filter_enabled=False, attack=0.001, decay=0.22, sustain=0.0, release=0.1, stereo_width=0.0),
        line([(s, 36, 1, 118) for s in (0, 6, 8, 14, 16, LAST)]), None),
    "snap": (0.55, dict(
        waveform="Triangle", noise=85.0, filter_mode="Band-pass", cutoff=1900.0, filter_resonance=45.0,
        attack=0.001, decay=0.09, sustain=0.0, release=0.07, stereo_width=0.5, reverb_size=35.0, reverb_mix=22.0),
        line([(s, 72, 1, v) for s, v in ((4, 112), (12, 112), (20, 105), (21, 118))]), None),
    "hat": (0.34, dict(
        waveform="Square", noise=100.0, filter_mode="High-pass", cutoff=7000.0, filter_resonance=20.0,
        attack=0.001, decay=0.035, sustain=0.0, release=0.03, stereo_width=0.8, amp_velocity=100.0),
        line([(s, 96, 1, 100 if s % 4 == 2 else 55) for s in range(LAST)]), None),
}
HALO = (0.50, dict(
    source="Granular", sample_root=60, grain_size=130.0, grain_density=55.0, grain_spray=0.12,
    grain_pitch_jitter=7.0, grain_size_spread=60.0, grain_pan_spread=100.0, filter_mode="High-pass", cutoff=700.0,
    attack=0.12, decay=0.5, sustain=0.8, release=0.5, stereo_width=1.0, reverb_size=70.0, reverb_damping=25.0,
    reverb_mix=35.0),
    line([(8, 60, 7, 60), (16, 60, 5, 70), (LAST, 60, 6, 112), (LAST, 72, 6, 80)]),
    # The cloud reads the hook roughly where the tune is, then holds the last hit.
    lambda t: dict(grain_position=min(0.72, max(0.02, (t - 0.1) / LENGTH))))


def render(vst, params, messages, automation, sample=None, length=LENGTH):
    plugin = pedalboard.load_plugin(vst)
    if sample is not None:
        load_sample(plugin, sample)
    for key, value in params.items():
        if key not in plugin.parameters:
            raise KeyError(f"no parameter {key!r} in this build")
        setattr(plugin, key, value)
    size, count = int(CHUNK * SR), round(length / CHUNK)
    queued = [[] for _ in range(count)]
    for when, message in messages:
        index, offset = divmod(int(round(when * SR)), size)
        queued[index].append(message.copy(time=offset / SR))
    out = []
    for i in range(count):
        for key, value in (automation(i * CHUNK) if automation else {}).items():
            setattr(plugin, key, value)
        out.append(plugin.process(sorted(queued[i], key=lambda m: m.time), CHUNK, SR, buffer_size=size, reset=i == 0))
    audio = np.concatenate(out, axis=1)
    if not np.isfinite(audio).all() or not np.any(audio):
        raise RuntimeError("a part rendered silent or not finite")
    return audio


def write(path, audio):
    with AudioFile(str(path), "w", SR, 2, bit_depth=24) as f:
        f.write(audio.astype(np.float32))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("vst")
    parser.add_argument("out", nargs="?", type=Path, default=Path(__file__).with_name("ringtone.wav"))
    parser.add_argument("--stems", type=Path, help="also write each part, at its level in the mix")
    args = parser.parse_args()
    vst = plugin_path(args.vst)
    stems = {name: render(vst, params, messages, auto) for name, (_, params, messages, auto) in PARTS.items()}
    with tempfile.TemporaryDirectory() as folder:
        hook = Path(folder) / "hook.wav"
        write(hook, stems["bell"] * 0.9 / np.abs(stems["bell"]).max())
        stems["halo"] = render(vst, HALO[1], HALO[2], HALO[3], hook)
    # Each part is set by its peak, so a gain means the same whatever the patch's own level is.
    gains = {name: part[0] for name, part in PARTS.items()} | {"halo": HALO[0]}
    stems = {name: audio * gains[name] / np.abs(audio).max() for name, audio in stems.items()}
    mix = sum(stems.values())
    fade = np.ones(mix.shape[1])
    fade[-int(FADE * SR):] = np.cos(np.linspace(0, np.pi / 2, int(FADE * SR))) ** 2
    scale = 10 ** (-1 / 20) / np.abs(mix * fade).max()
    write(args.out, mix * fade * scale)
    if args.stems:
        args.stems.mkdir(parents=True, exist_ok=True)
        for name, audio in stems.items():
            write(args.stems / f"{name}.wav", audio * fade * scale)
    print(f"{args.out}: {mix.shape[1] / SR:.3f} s, {len(stems)} parts")
    return 0


if __name__ == "__main__":
    sys.exit(main())
