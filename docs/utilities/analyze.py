#!/usr/bin/env python3
"""Measure an audio file and print a short plain-text report (to paste into a bug report or chat).

    python docs/utilities/analyze.py file.wav
    python docs/utilities/analyze.py file.wav --start 12 --end 14     # analyse only seconds 12 to 14 (one note, one section)

The report covers, in this order:
  1. level: sample peak, 4x-oversampled peak, RMS, crest factor, clipped samples, DC offset
  2. stereo: L/R correlation and side/mid level
  3. spectrum: energy per frequency band, spectral centroid, 95 % rolloff, strongest peaks
     (with the nearest MIDI note and the error in cents)
  4. time: loudness range over 50 ms frames, and RMS level in about 12 equal slices

Needs numpy and scipy, plus soundfile (WAV, FLAC) or pedalboard (also reads MP3).
"""
import argparse
import os
import numpy as np
from scipy import signal


def load(path):
    """Read an audio file. Returns (samples, sample_rate).

    samples is a float64 array shaped (channels, frames), scaled to -1.0 .. +1.0.
    Tries soundfile first; if it is missing or cannot decode the format, falls back to pedalboard,
    which also decodes MP3. A missing file raises FileNotFoundError at once.
    """
    if not os.path.isfile(path):
        raise FileNotFoundError(path)
    try:
        import soundfile as sf
        x, sr = sf.read(path, always_2d=True)    # soundfile gives (frames, channels); transpose it
        return x.T.astype(np.float64), float(sr)
    except (ImportError, RuntimeError):
        # soundfile is not installed (ImportError) or libsndfile cannot decode this format (RuntimeError).
        from pedalboard.io import AudioFile
        with AudioFile(path) as f:
            return f.read(f.frames).astype(np.float64), float(f.samplerate)


def db(v):
    """Linear amplitude to dB (relative to 1.0 = full scale). The 1e-12 floor stops log10(0) = -inf."""
    return 20 * np.log10(max(float(v), 1e-12))


def report(path, start=None, end=None):
    """Print the full analysis of one file. start and end are optional times in seconds."""
    x, sr = load(path)
    # Optional time slice: convert seconds to sample indices. A missing end means "to the end".
    if start is not None or end is not None:
        a = int((start or 0) * sr)
        b = int(end * sr) if end is not None else x.shape[1]
        x = x[:, a:b]
    if x.shape[0] == 1:
        # Mono file: treat it as a stereo file with identical channels, so the stereo maths below works.
        x = np.vstack([x[0], x[0]])
    n_channels = x.shape[0]
    x = x[:2]            # channels beyond the first two are ignored by every measurement below
    L, R = x[0], x[1]
    mono = 0.5 * (L + R)
    n = mono.size
    # The Welch spectrum below uses 8192-sample windows, so shorter audio cannot be analysed.
    if n < 8192:
        raise SystemExit("Section too short: need at least 8192 samples (about 0.2 s).")
    print(f"file: {path}\nrate: {sr:.0f} Hz   length: {n / sr:.1f} s   channels: {n_channels}")
    # --- Level ---
    peak = np.max(np.abs(x))
    # Inter-sample ("true") peak estimate: upsample 4x and take the largest value. It can exceed the
    # sample peak when the waveform rises between two samples. Measured on both channels.
    over = np.max(np.abs(signal.resample_poly(x, 4, 1, axis=1)))
    # RMS and crest factor are taken on the mono sum, so the crest uses the mono peak (same signal).
    rms = np.sqrt(np.mean(mono ** 2))
    mono_peak = np.max(np.abs(mono))
    print(f"sample peak: {db(peak):.1f} dBFS   4x-oversampled peak: {db(over):.1f} dBFS   "
          f"mono RMS: {db(rms):.1f} dBFS   mono crest: {db(mono_peak) - db(rms):.1f} dB")
    # Samples within 0.1 % of full scale count as clipped; a mean far from 0 means a DC offset.
    print(f"samples at or above 0.999: {int(np.sum(np.abs(x) >= 0.999))}   DC offset: {mono.mean():.2e}")
    # --- Stereo ---
    # Mid/side split. Correlation +1 = mono, 0 = unrelated channels, -1 = out of phase.
    # A silent channel has zero variance (corrcoef is undefined), so report 1.0 instead.
    M, S = 0.5 * (L + R), 0.5 * (L - R)
    corr = np.corrcoef(L, R)[0, 1] if np.std(L) > 0 and np.std(R) > 0 else 1.0
    sm = db(np.sqrt(np.mean(S ** 2))) - db(np.sqrt(np.mean(M ** 2)))
    print(f"stereo correlation: {corr:.2f}   side/mid level: {sm:.1f} dB")
    # --- Spectrum ---
    # Welch power spectral density of the mono sum (f in Hz, p in power per Hz). tot is the total power,
    # with a tiny floor so that a silent file does not divide by zero.
    f, p = signal.welch(mono, sr, nperseg=8192)
    tot = p.sum() or 1e-30
    bands = [(0, 20, "below 20 Hz"), (20, 60, "sub"), (60, 250, "bass"), (250, 500, "low-mid"), (500, 2000, "mid"),
             (2000, 4000, "upper-mid"), (4000, 8000, "presence"), (8000, 12000, "brilliance"),
             (12000, 16000, "air"), (16000, sr, "above 16 kHz")]
    print("energy by band (% of total):")
    for lo, hi, name in bands:
        # Half-open band [lo, hi). The bands cover 0 Hz up to the Nyquist frequency, so they sum to 100 %.
        sel = (f >= lo) & (f < hi)
        print(f"  {name:13s} {lo:>6.0f}-{hi:<6.0f} Hz  {100 * p[sel].sum() / tot:5.1f} %")
    # Spectral centroid = power-weighted mean frequency (a "brightness" figure).
    # Rolloff = the frequency below which 95 % of the energy lies (found on the cumulative sum).
    cum = np.cumsum(p) / tot
    print(f"spectral centroid: {(f * p).sum() / tot:.0f} Hz   95% rolloff: {f[min(np.searchsorted(cum, 0.95), len(f) - 1)]:.0f} Hz")
    # Peak picking on the dB spectrum: a peak must stand 12 dB above its surroundings (prominence)
    # and be at least 6 bins (about 32 Hz at 48 kHz) from the next one. Keep the 8 strongest.
    peaks, _ = signal.find_peaks(10 * np.log10(p + 1e-18), prominence=12, distance=6)
    top = sorted(peaks, key=lambda i: -p[i])[:8]
    print("strongest spectral peaks (Hz, dB re strongest, nearest note, cents off):")
    ref = p[top[0]] if top else 1
    for i in sorted(top):
        # Frequency to fractional MIDI note (A4 = 440 Hz = note 69), then the nearest whole note
        # and how far off it is in cents (hundredths of a semitone).
        midi = 69 + 12 * np.log2(f[i] / 440.0)
        k = int(round(midi))
        name = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"][k % 12] + str(k // 12 - 1)
        print(f"  {f[i]:8.1f}  {10 * np.log10(p[i] / ref):6.1f}   {name:>4s}  {100 * (midi - k):+4.0f}")
    # --- Time ---
    # RMS in consecutive 50 ms frames (the last partial frame is dropped).
    seg = max(1, int(sr * 0.05))
    env = np.array([np.sqrt(np.mean(mono[i:i + seg] ** 2)) for i in range(0, n - seg, seg)])
    print(f"loudness over time (50 ms frames, dB): min {db(env.min()):.1f}  "
          f"median {db(np.median(env)):.1f}  max {db(env.max()):.1f}")
    # Level in slices of whole seconds, chosen to give about 12 slices. Files shorter than one
    # such slice are reported as one slice.
    sec = max(1, int(round(n / sr / 12)))
    slice_len = min(int(sr * sec), n)    # a file shorter than one slice is reported as a single slice
    print(f"level every {sec} s (dB RMS):", " ".join(
        f"{db(np.sqrt(np.mean(mono[i:i + slice_len] ** 2))):.0f}" for i in range(0, n - slice_len + 1, slice_len)))

if __name__ == "__main__":
    # Command line: analyze.py FILE [--start SECONDS] [--end SECONDS]
    ap = argparse.ArgumentParser()
    ap.add_argument("file")
    ap.add_argument("--start", type=float)
    ap.add_argument("--end", type=float)
    a = ap.parse_args()
    report(a.file, a.start, a.end)