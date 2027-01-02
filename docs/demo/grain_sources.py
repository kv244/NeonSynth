# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""
Five recordings made for the Granular source (v1.18.4), for LOAD. Each is built so that one thing
grains can do, and plain sample playback cannot, is easy to hear:

  talking-machine-C3    a synthetic voice says "neon synth" on one pitch: stretch it, or stop on a vowel
  drum-bar-120-C4       one bar of drums at 120 BPM: any tempo at any pitch, chords that stay in time
  rising-notes-C4       eight plucked notes, one after another: SPRAY turns the tune into a chord
  struck-bell-C4        one bell stroke, bright to dark: hold the instant of the strike, or run it backwards
  harmonic-ladder-C3    a tone that gains one harmonic at a time, 1 to 32: POS becomes a tone control

The drums and the plucked notes are NeonSynth presets; the other three are written out below as
sums of sines, so nothing here was recorded or borrowed. Mono 24-bit FLAC at 48 kHz, -1 dBFS.

    python docs/demo/grain_sources.py path/to/NeonSynth.vst3 [out_folder]

The default folder is demos/samples/grains/. Needs numpy, mido and pedalboard (the test requirements).
"""
import sys
from pathlib import Path

import numpy as np
import pedalboard
from pedalboard.io import AudioFile

from render_presets import load, note, plugin_path

SR = 48000
C3, C4 = 130.8128, 261.6256   # Hz; MIDI 48 and 60, as the manual names them


def smooth(times: list, values: list, t: np.ndarray, width: float = 0.03) -> np.ndarray:
    """Straight lines through the points, rounded off over `width` seconds (a mouth glides)."""
    curve = np.interp(t, times, values)
    window = np.hanning(int(width * SR) | 1)
    padded = np.pad(curve, window.size // 2, mode="edge")
    return np.convolve(padded, window / window.sum(), mode="valid")


def noise_band(size: int, low: float, high: float, seed: int) -> np.ndarray:
    """White noise kept between two frequencies, at RMS 1."""
    spectrum = np.fft.rfft(np.random.default_rng(seed).standard_normal(size))
    f = np.fft.rfftfreq(size, 1.0 / SR)
    spectrum *= 1.0 / np.sqrt(1.0 + (low / np.maximum(f, 1.0)) ** 8) / np.sqrt(1.0 + (f / high) ** 8)
    band = np.fft.irfft(spectrum, size)
    return band / np.sqrt(np.mean(band ** 2))


# "Neon synth": (sound, seconds, F1, F2, F3 in Hz, voice level, hiss level, hiss band in Hz).
# The formants are the usual textbook ones for a low voice; n is a hum with the mouth closed.
SPEECH = [
    ("n", 0.14, 260, 1300, 2400, 0.35, 0.0), ("ee", 0.26, 280, 2250, 2950, 1.0, 0.0),
    ("o", 0.34, 560, 900, 2450, 1.0, 0.0), ("n", 0.20, 260, 1300, 2400, 0.35, 0.0),
    ("s", 0.20, 300, 1700, 2600, 0.0, 0.16), ("i", 0.26, 400, 1950, 2600, 1.0, 0.0),
    ("n", 0.18, 260, 1300, 2400, 0.35, 0.0), ("th", 0.24, 300, 1400, 2500, 0.0, 0.05),
]


def talking_machine() -> np.ndarray:
    """A voice as a sum of harmonics: each one's level is read off the mouth's resonances, which move."""
    total = sum(s[1] for s in SPEECH) + 0.10
    t = np.arange(int(total * SR)) / SR
    times, rows, at = [0.0], [[*SPEECH[0][2:5], 0.0, 0.0]], 0.0
    for _, length, *formants, voiced, hiss in SPEECH:   # each sound holds its middle half, then glides on
        times += [at + 0.25 * length, at + 0.75 * length]
        rows += [[*formants, voiced, hiss]] * 2
        at += length
    times.append(total)
    rows.append([*SPEECH[-1][2:5], 0.0, 0.0])
    f1, f2, f3, voiced, hiss = (smooth(times, column, t) for column in zip(*rows, strict=True))
    out = np.zeros_like(t)
    for k in range(1, int(6000 / C3)):
        f = k * C3
        level = np.zeros_like(t)
        for centre, width, gain in ((f1, 80.0, 1.0), (f2, 110.0, 0.55), (f3, 170.0, 0.35), (3600.0, 300.0, 0.12)):
            level += gain / np.sqrt(1.0 + ((f - centre) / width) ** 2)
        out += level / k ** 0.5 * np.sin(2 * np.pi * f * t + 0.7 * k * k)   # spread phases: no sharp pulse
    out *= voiced / np.abs(out).max()
    return out + hiss * np.where(t < 1.4, noise_band(t.size, 4500, 9500, 1), noise_band(t.size, 1800, 8000, 2))


def harmonic_ladder() -> np.ndarray:
    """A sawtooth built one harmonic at a time: harmonic k (level 1/k) joins k - 1 steps in."""
    step, count = 0.25, 32
    t = np.arange(int(step * count * SR)) / SR
    out = np.zeros_like(t)
    for k in range(1, count + 1):
        out += np.clip((t - (k - 1) * step) / 0.02 + (k == 1), 0.0, 1.0) / k * np.sin(2 * np.pi * k * C3 * t)
    return out


def struck_bell() -> np.ndarray:
    """Partials of a church bell (ratios to the strike note), the high ones dying first, and a hammer's tick."""
    t = np.arange(int(5.0 * SR)) / SR
    out = 0.5 * noise_band(t.size, 2500, 9000, 3) * np.exp(-t / 0.006)
    for ratio, level, life in ((0.5, 0.5, 2.2), (1.0, 0.8, 1.6), (1.2, 0.7, 1.3), (1.5, 0.35, 1.0), (2.0, 1.0, 0.9),
                               (2.5, 0.4, 0.5), (3.01, 0.5, 0.4), (4.17, 0.5, 0.25), (5.43, 0.45, 0.16),
                               (6.8, 0.4, 0.11), (8.21, 0.35, 0.08), (10.4, 0.3, 0.05), (13.1, 0.25, 0.035)):
        out += level * np.exp(-t / life) * np.sin(2 * np.pi * ratio * C4 * t + ratio)
    return out


def preset_part(plugin, names: list, name: str, events: list, seconds: float, **changes) -> np.ndarray:
    """A preset playing these notes, dry and mono."""
    load(plugin, names, name)
    for key, value in {"echo_mix": 0.0, "reverb_mix": 0.0, **changes}.items():
        setattr(plugin, key, value)
    events = sorted(events, key=lambda m: m.time)
    return plugin(events, duration=seconds, sample_rate=SR, num_channels=2, reset=True).mean(axis=0)


def drum_bar(plugin, names: list) -> np.ndarray:
    """Kick, snare and hats on sixteenths, exactly one bar (2 s) long, so it loops and syncs."""
    six = 60.0 / 120.0 / 4
    hat = {"waveform": "Square", "noise": 100.0, "filter_mode": "High-pass", "cutoff": 7000.0,
           "pitch_env_amount": 0.0, "filter_env_amount": 0.0, "decay": 0.035, "sustain": 0.0, "release": 0.03}
    hat = {k: v for k, v in hat.items() if k in plugin.parameters}
    parts = [("Beater Kick", 36, [(0, 120), (6, 95), (10, 115)], 1.0, {}),
             ("Tuned Snare", 52, [(4, 115), (12, 120), (15, 60)], 0.8, {}),
             ("Tuned Snare", 84, [(s, 110 if s % 4 == 2 else 65) for s in range(0, 16, 2)], 0.35, hat)]
    bar = np.zeros(round(16 * six * SR))
    for name, key, hits, gain, changes in parts:
        events = [m for step, velocity in hits for m in note(key, step * six, step * six + 0.1, velocity)]
        part = preset_part(plugin, names, name, events, 16 * six, **changes)
        bar += gain * part / np.abs(part).max()
    return bar


def rising_notes(plugin, names: list) -> np.ndarray:
    """C D E G A C D E, half a second each: a tune whose notes also make a chord."""
    events = [m for i, key in enumerate((60, 62, 64, 67, 69, 72, 74, 76)) for m in note(key, i * 0.5, i * 0.5 + 0.47, 100)]
    return preset_part(plugin, names, "FM Electric Piano", events, 4.0, release=0.05)


def finish(audio: np.ndarray) -> np.ndarray:
    """2 ms fades, so a loop or a cut does not click, and -1 dBFS."""
    fade = np.linspace(0.0, 1.0, int(0.002 * SR))
    audio = audio.copy()
    audio[:fade.size] *= fade
    audio[-fade.size:] *= fade[::-1]
    return (audio * 10 ** (-1 / 20) / np.abs(audio).max()).astype(np.float32)


def make_all(plugin) -> dict:
    """{file name without .flac: mono audio}, in the order the demo plays them."""
    names = list(plugin.parameters["program"].valid_values)
    return {name: finish(audio) for name, audio in (
        ("talking-machine-C3", talking_machine()), ("drum-bar-120-C4", drum_bar(plugin, names)),
        ("rising-notes-C4", rising_notes(plugin, names)), ("struck-bell-C4", struck_bell()),
        ("harmonic-ladder-C3", harmonic_ladder()))}


def write_all(plugin, out: Path) -> list:
    out.mkdir(parents=True, exist_ok=True)
    paths = []
    for name, audio in make_all(plugin).items():
        paths.append(out / f"{name}.flac")
        with AudioFile(str(paths[-1]), "w", SR, 1, bit_depth=24) as f:
            f.write(audio[np.newaxis, :])
    return paths


def main() -> int:
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    default = Path(__file__).resolve().parents[2] / "demos" / "samples" / "grains"
    for path in write_all(pedalboard.load_plugin(plugin_path(sys.argv[1])), Path(sys.argv[2]) if len(sys.argv) > 2 else default):
        print(f"  {path.name}  ({path.stat().st_size / 1e6:.2f} MB)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
