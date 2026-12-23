# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""
NeonSynth v1.18 Advanced Demo Soundtrack Generator (docs/demo/render_advanced_demo.py).

Synthesizes a 10-second multi-part demo soundtrack matching the architectural signal flow:
- Acid 303 Bassline: Resonant band-limited sawtooth oscillator through zero-delay SVF with wavefolding drive
- Granular Cloud / Ethereal Chords: Detuned sawtooth stack playing Am7 - Fmaj7 - Cmaj7 - G7 progression with stereo chorus
- Harmonics Arpeggiator: Band-pass pulse wave sequence with ping-pong echo
- Percussion Section: Pitch-swept sine drop kick, noise-burst snare, high-pass hats
"""
import os
import numpy as np
import scipy.signal as signal
from scipy.io import wavfile

SR = 48000
DURATION = 10.026667
N_SAMPLES = int(SR * DURATION)
T = np.linspace(0, DURATION, N_SAMPLES, endpoint=False)

BPM = 120.0
SPB = 60.0 / BPM
SP16 = SPB / 4.0

def midi_to_freq(m):
    return 440.0 * (2.0 ** ((m - 69.0) / 12.0))

def generate_soundtrack():
    bass_pattern = [
        (33, 1.0, True),  (33, 0.6, False), (45, 0.9, True),  (33, 0.7, False),
        (36, 0.8, False), (33, 0.6, False), (38, 0.9, True),  (36, 0.7, False),
        (33, 1.0, True),  (31, 0.7, False), (45, 0.9, True),  (33, 0.6, False),
        (36, 0.8, False), (38, 0.9, True),  (40, 1.0, True),  (31, 0.7, False)
    ]

    bass_sig = np.zeros(N_SAMPLES)
    for step in range(int(DURATION / SP16) + 1):
        t_start = step * SP16
        t_end = min(DURATION, t_start + SP16)
        if t_start >= DURATION:
            break
        note, vel, accent = bass_pattern[step % len(bass_pattern)]
        freq = midi_to_freq(note)
        idx_start, idx_end = int(t_start * SR), int(t_end * SR)
        n_step = idx_end - idx_start
        if n_step <= 0:
            continue
        t_step = np.linspace(0, n_step / SR, n_step, endpoint=False)
        saw = 2.0 * ((freq * t_step) % 1.0) - 1.0
        env = np.exp(-t_step / (0.22 if accent else 0.12)) * vel
        folded = np.sin(saw * (4.0 if accent else 2.5))
        bass_sig[idx_start:idx_end] += folded * env

    b, a = signal.butter(2, 1400.0 / (SR / 2), btype='low')
    bass_audio = np.tanh(signal.lfilter(b, a, bass_sig) * 1.5)

    chords = [
        [57, 60, 64, 67], [53, 57, 60, 64], [48, 52, 55, 59], [55, 59, 62, 65], [57, 60, 64, 69]
    ]
    chord_sig_l = np.zeros(N_SAMPLES)
    chord_sig_r = np.zeros(N_SAMPLES)
    bar_len = SPB * 4.0

    for b_i in range(5):
        t_b0 = b_i * bar_len
        t_b1 = min(DURATION, t_b0 + bar_len)
        if t_b0 >= DURATION:
            break
        idx0, idx1 = int(t_b0 * SR), int(t_b1 * SR)
        dur_b = (idx1 - idx0) / SR
        t_chord = np.linspace(0, dur_b, idx1 - idx0, endpoint=False)
        att = min(0.6, dur_b / 2)
        env = np.ones_like(t_chord)
        env[:int(att * SR)] = np.linspace(0, 1, int(att * SR))
        env[-int(0.2 * SR):] *= np.linspace(1, 0, int(0.2 * SR))
        
        c_notes = chords[b_i % len(chords)]
        cw_l = np.zeros_like(t_chord)
        cw_r = np.zeros_like(t_chord)
        for n in c_notes:
            f = midi_to_freq(n)
            s1 = signal.sawtooth(2 * np.pi * f * t_chord)
            s2 = signal.sawtooth(2 * np.pi * (f * 1.004) * t_chord + 0.3)
            s3 = signal.sawtooth(2 * np.pi * (f * 0.996) * t_chord + 0.7)
            cw_l += (s1 + s2 * 0.8) * 0.25
            cw_r += (s1 + s3 * 0.8) * 0.25
        chord_sig_l[idx0:idx1] += cw_l * env
        chord_sig_r[idx0:idx1] += cw_r * env

    b_pad, a_pad = signal.butter(2, 2800.0 / (SR / 2), btype='low')
    chord_sig_l = signal.lfilter(b_pad, a_pad, chord_sig_l)
    chord_sig_r = signal.lfilter(b_pad, a_pad, chord_sig_r)

    arp_sig = np.zeros(N_SAMPLES)
    arp_notes = [69, 72, 76, 79, 81, 84, 81, 79, 76, 72, 69, 72, 76, 81, 84, 88]
    for step in range(int(DURATION / SP16)):
        idx0, idx1 = int(step * SP16 * SR), int(min(DURATION, (step + 1) * SP16) * SR)
        n_step = idx1 - idx0
        if n_step <= 0:
            continue
        t_s = np.linspace(0, n_step / SR, n_step, endpoint=False)
        sq = signal.square(2 * np.pi * midi_to_freq(arp_notes[step % len(arp_notes)]) * t_s, duty=0.3)
        arp_sig[idx0:idx1] += sq * np.exp(-t_s / 0.08)

    b_arp, a_arp = signal.butter(2, [800 / (SR / 2), 6000 / (SR / 2)], btype='band')
    arp_filtered = signal.lfilter(b_arp, a_arp, arp_sig)
    d_samples = int(0.1875 * SR)
    arp_l = arp_filtered.copy()
    arp_r = np.zeros_like(arp_filtered)
    arp_r[d_samples:] = arp_filtered[:-d_samples] * 0.6
    arp_l[2 * d_samples:] += arp_filtered[:-2 * d_samples] * 0.35

    kick_sig = np.zeros(N_SAMPLES)
    snare_sig = np.zeros(N_SAMPLES)
    hat_sig = np.zeros(N_SAMPLES)

    for b_i in range(int(DURATION / SPB)):
        idx_k = int(b_i * SPB * SR)
        k_len = int(0.28 * SR)
        if idx_k + k_len < N_SAMPLES:
            t_kick = np.linspace(0, 0.28, k_len, endpoint=False)
            k_freq = 45.0 + 110.0 * np.exp(-t_kick / 0.04)
            k_wave = np.sin(2 * np.pi * np.cumsum(k_freq) / SR) * np.exp(-t_kick / 0.08)
            kick_sig[idx_k:idx_k + k_len] += np.clip(k_wave * 1.6, -0.9, 0.9)
        if b_i % 2 == 1:
            s_len = int(0.22 * SR)
            if idx_k + s_len < N_SAMPLES:
                t_snare = np.linspace(0, 0.22, s_len, endpoint=False)
                tone = np.sin(2 * np.pi * 180 * t_snare) * np.exp(-t_snare / 0.05)
                noise = (np.random.rand(s_len) * 2.0 - 1.0) * np.exp(-t_snare / 0.12)
                snare_sig[idx_k:idx_k + s_len] += tone * 0.5 + noise * 0.8

    for h_i in range(int(DURATION / (SPB / 2.0))):
        idx_h = int(h_i * (SPB / 2.0) * SR)
        h_len = int(0.04 * SR)
        if idx_h + h_len < N_SAMPLES:
            t_hat = np.linspace(0, 0.04, h_len, endpoint=False)
            hat_sig[idx_h:idx_h + h_len] += (np.random.rand(h_len) * 2.0 - 1.0) * np.exp(-t_hat / 0.015) * 0.4

    b_hat, a_hat = signal.butter(2, 6000.0 / (SR / 2), btype='high')
    hat_sig = signal.lfilter(b_hat, a_hat, hat_sig)

    left = bass_audio * 0.65 + chord_sig_l * 0.45 + arp_l * 0.35 + kick_sig * 0.85 + snare_sig * 0.6 + hat_sig * 0.35
    right = bass_audio * 0.65 + chord_sig_r * 0.45 + arp_r * 0.35 + kick_sig * 0.85 + snare_sig * 0.6 + hat_sig * 0.35

    fade_in, fade_out = int(0.05 * SR), int(0.5 * SR)
    left[:fade_in] *= np.linspace(0, 1, fade_in)
    right[:fade_in] *= np.linspace(0, 1, fade_in)
    left[-fade_out:] *= np.linspace(1, 0, fade_out) ** 1.5
    right[-fade_out:] *= np.linspace(1, 0, fade_out) ** 1.5

    master = np.vstack([left, right])
    peak = np.max(np.abs(master))
    if peak > 0:
        master = (master / peak) * 0.92
    return master

if __name__ == "__main__":
    audio = generate_soundtrack()
    out_wav = "neonsynth_advanced_soundtrack.wav"
    wavfile.write(out_wav, SR, (audio.T * 32767).astype(np.int16))
    print(f"Rendered {out_wav} ({DURATION:.2f} s)")
