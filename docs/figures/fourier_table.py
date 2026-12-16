# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
"""Draws the waveform thumbnails of the book's Fourier-series table (Chapter M3, §M3.1)
and checks every formula in that table against a sampled period.

    python docs/figures/fourier_table.py                    # draws docs/theory/images/fourier-table-<n>-<name>.{svg,png}
    python docs/figures/fourier_table.py --verify           # checks the formulas only (numpy)
    python docs/figures/fourier_table.py --out some/folder

Every waveform has period 1 (phase t in cycles, as in NeonSynth) and amplitude A. The thumbnails
are the partial sums of the very series printed in the table (the first 25 terms, so the Gibbs ripple
shows), drawn over the ideal wave in grey; the formulas themselves are table text in the book, not
part of the image. The check computes each coefficient by FFT of a finely sampled period and
compares it with the closed form, for A = 1 and A = 0.37 and several harmonics.
"""
import argparse
import pathlib

import numpy as np

HERE = pathlib.Path(__file__).resolve().parent
N = 1 << 14                                   # samples per period for the check
TERMS = 25


# ---------------------------------------------------------------- the waves (ideal) and their series
def square_sin(t, A):
    return np.where(t % 1 < 0.5, A, -A)


def square_cos(t, A):            # +A for |t| < 1/4
    u = t % 1
    return np.where((u < 0.25) | (u >= 0.75), A, -A)


def pulse(t, A, p):              # A for |t| < p/2 (centred), 0 elsewhere in the period
    u = (t + 0.5) % 1 - 0.5
    return np.where(np.abs(u) < p / 2, A, 0.0)


def tri_ns(t, A):                # -A at t = 0, +A at t = 1/2  (NeonSynth TRIANGLE)
    u = t % 1
    return A * np.where(u < 0.5, 4 * u - 1, 3 - 4 * u)


def tri_zero_unit(t):
    u = t % 1
    return np.where(u < 0.25, 4 * u, np.where(u < 0.75, 2 - 4 * u, 4 * u - 4))


def saw_ns(t, A):                # A (2t - 1) on [0,1)  (NeonSynth SAWTOOTH)
    return A * (2 * (t % 1) - 1)


def saw_back(t, A):              # A (1 - t) on [0,1): jumps up to A at t = 0, falls to 0
    return A * (1 - (t % 1))


def fullwave(t, A):              # A |sin(pi t)|
    return A * np.abs(np.sin(np.pi * t))


def halfwave(t, A):              # A sin(2 pi t) for t < 1/2, else 0
    u = t % 1
    return np.where(u < 0.5, A * np.sin(2 * np.pi * u), 0.0)


def series(spec, t, A, kmax=TERMS):
    """Evaluates a series given as (dc, [(k, kind, coefficient)]) at t."""
    dc, terms = spec(A, kmax)
    y = np.full_like(t, dc, dtype=float)
    for k, kind, c in terms:
        y += c * (np.sin(2 * np.pi * k * t) if kind == "sin" else np.cos(2 * np.pi * k * t))
    return y


def sp_square_sin(A, kmax):
    return 0.0, [(k, "sin", 4 * A / (np.pi * k)) for k in range(1, kmax + 1, 2)]


def sp_square_cos(A, kmax):
    return 0.0, [(k, "cos", 4 * A / (np.pi * k) * (-1) ** ((k - 1) // 2)) for k in range(1, kmax + 1, 2)]


def make_sp_pulse(p):
    def sp(A, kmax):
        return A * p, [(k, "cos", 2 * A / (np.pi * k) * np.sin(np.pi * k * p)) for k in range(1, kmax + 1)]
    return sp


def sp_tri_ns(A, kmax):
    return 0.0, [(k, "cos", -8 * A / (np.pi ** 2 * k ** 2)) for k in range(1, kmax + 1, 2)]


def sp_tri_zero(A, kmax):
    return 0.0, [(k, "sin", 8 * A / (np.pi ** 2 * k ** 2) * (-1) ** ((k - 1) // 2)) for k in range(1, kmax + 1, 2)]


def sp_saw_ns(A, kmax):
    return 0.0, [(k, "sin", -2 * A / (np.pi * k)) for k in range(1, kmax + 1)]


def sp_saw_back(A, kmax):
    return A / 2, [(k, "sin", A / (np.pi * k)) for k in range(1, kmax + 1)]


def sp_full(A, kmax):
    return 2 * A / np.pi, [(k, "cos", 4 * A / (np.pi * (1 - 4 * k * k))) for k in range(1, kmax + 1)]


def sp_half(A, kmax):
    terms = [(1, "sin", A / 2)] + [(k, "cos", 2 * A / (np.pi * (1 - k * k))) for k in range(2, kmax + 1, 2)]
    return A / np.pi, terms


DUTY = 0.25
ROWS = [  # key, title, ideal, series
    ("square-sin", "Square, sine form", square_sin, sp_square_sin),
    ("square-cos", "Square, cosine form", square_cos, sp_square_cos),
    ("pulse", "Pulse train, duty 1/4", lambda t, A: pulse(t, A, DUTY), make_sp_pulse(DUTY)),
    ("tri-ns", "Triangle (NeonSynth)", tri_ns, sp_tri_ns),
    ("tri-zero", "Triangle, sine form", lambda t, A: A * tri_zero_unit(t), sp_tri_zero),
    ("saw", "Sawtooth, rising (NeonSynth)", saw_ns, sp_saw_ns),
    ("saw-back", "Sawtooth, backward", saw_back, sp_saw_back),
    ("full", "Full-wave rectified sine", fullwave, sp_full),
    ("half", "Half-wave rectified sine", halfwave, sp_half),
]


def verify():
    t = np.arange(N) / N
    worst = {}
    for A in (1.0, 0.37):
        for key, _, ideal, sp in ROWS:
            x = ideal(t, A)
            X = np.fft.rfft(x) / N
            dc, terms = sp(A, 200)
            err = abs(X[0].real - dc)
            seen = set()
            for k, kind, c in terms:
                seen.add(k)
                got = 2 * X[k].real if kind == "cos" else -2 * X[k].imag
                err = max(err, abs(got - c))
            for k in range(1, 200):                      # every harmonic the series leaves out must be 0
                if k not in seen:
                    err = max(err, abs(2 * X[k]))
            worst[key] = max(worst.get(key, 0.0), err)
    for key, e in worst.items():
        print(f"{key:12s} max |FFT - closed form| over k <= 199, A = 1 and 0.37: {e:.2e}")
        assert e < 1e-3, key                              # a jump's sample step limits the FFT's accuracy
    # NeonSynth's own conventions, against what Oscillator::textbookValue returns
    for A in (1.0,):
        assert np.allclose(square_sin(t, 1), np.where(t < 0.5, 1, -1))
        assert np.allclose(tri_ns(t, 1), np.where(t < 0.5, 4 * t - 1, 3 - 4 * t))
        assert np.allclose(saw_ns(t, 1), 2 * t - 1)
    # the presets of Wavetable.h: x = (4/pi) sum a_k sin(2 pi k t + phi_k)
    g = 4 / np.pi
    k = np.arange(1, 33)
    presets = {"square": (np.where(k % 2 == 1, 1.0 / k, 0.0), np.zeros(32), "square-sin"),
               "saw": (0.5 / k, np.full(32, np.pi), "saw"),
               "triangle": (np.where(k % 2 == 1, 2 / (np.pi * k * k), 0.0), np.full(32, 1.5 * np.pi), "tri-ns")}
    for name, (a, phi, key) in presets.items():
        ours = {r[0]: r[3] for r in ROWS}[key]
        y = sum(g * a[i] * np.sin(2 * np.pi * (i + 1) * t + phi[i]) for i in range(32))
        ref = series(ours, t, 1.0, 32)
        print(f"preset {name:9s} vs the table's series, 32 terms: max difference {np.max(np.abs(y - ref)):.2e}")
        assert np.allclose(y, ref, atol=1e-9)
    # the forms the table quotes in words: the saw through zero, and CUSTOM phases for the shifted waves
    A_ = 0.37
    away = np.abs(t - 0.5) > 0.01                      # the jumps sit at t = 1/2 here
    assert np.allclose(saw_ns(t + 0.5, A_)[away], series(lambda a, m: (0.0, [(k, "sin", 2 * a / (np.pi * k) * (-1) ** (k + 1)) for k in range(1, m + 1)]), t, A_, 4000)[away], atol=2e-3)
    kk = np.arange(1, 33, 2)
    def cus(a, ph):
        return sum(4 / np.pi * a[i] * np.sin(2 * np.pi * k * t + ph[i]) for i, k in enumerate(kk))
    assert np.allclose(cus(1.0 / kk, kk * np.pi / 2), series(sp_square_cos, t, 1.0, 31), atol=1e-9)         # row 2
    assert np.allclose(cus(2 / (np.pi * kk ** 2), np.where(kk % 4 == 1, 0.0, np.pi)), series(sp_tri_zero, t, 1.0, 31), atol=1e-9)  # row 5
    away0 = np.minimum(t, 1 - t) > 0.1
    assert np.allclose(series(sp_saw_back, t, 1.0, 400)[away0], (0.5 - 0.5 * saw_ns(t, 1.0))[away0], atol=5e-3)  # row 7 = 1/2 - saw/2, up to Gibbs
    # a pulse train as a gate: p = duty; the starting-at-0 form is the centred form delayed by p/2
    p = 0.3
    y = pulse(t - p / 2, 1, p)
    X = np.fft.rfft(y) / N
    for kk in (1, 2, 3, 5):
        want = 2 / (np.pi * kk) * np.sin(np.pi * kk * p)
        got = 2 * abs(X[kk])
        assert abs(got - abs(want)) < 1e-3, (kk, got, want)
    print("verification passed")


# ---------------------------------------------------------------- the thumbnails
def draw(out):
    """One small picture per row: fourier-table-<n>-<key>.svg/.png, 40 x 17 mm."""
    import matplotlib.pyplot as plt

    import figstyle as fs

    ts = np.linspace(-0.25, 1.25, 6001)
    paths = []
    for r, (key, title, ideal, sp) in enumerate(ROWS):
        fig = plt.figure(figsize=(40 * fs.MM, 17 * fs.MM))
        ax = fig.add_axes([0.17, 0.2, 0.8, 0.76])
        y = ideal(ts, 1.0)
        jump = np.abs(np.diff(y, prepend=y[0])) > 0.5 * (np.max(y) - np.min(y))
        ax.axhline(0, color=fs.LIGHT, lw=0.5)
        ax.plot(ts, np.where(jump, np.nan, y), color=fs.GREY, lw=1.8, alpha=0.55, solid_capstyle="butt")
        ax.plot(ts, series(sp, ts, 1.0, TERMS), color=fs.INK, lw=0.7)
        ax.set_xlim(-0.25, 1.25)
        ax.set_ylim(-1.4, 1.4)
        ax.set_yticks([-1, 0, 1])
        ax.set_yticklabels(["-A", "0", "A"], fontsize=6.5)
        ax.set_xticks([0, 0.5, 1])
        ax.set_xticklabels(["0", "1/2", "1"], fontsize=6.5)
        ax.tick_params(length=2, pad=1)
        paths.append(fs.save(fig, out, f"fourier-table-{r + 1}-{key}"))
    return paths


if __name__ == "__main__":
    ap = argparse.ArgumentParser()
    ap.add_argument("--verify", action="store_true", help="check the formulas only")
    ap.add_argument("--out", default=str(HERE.parent / "theory" / "images"))
    args = ap.parse_args()
    verify()
    if not args.verify:
        import sys

        sys.path.insert(0, str(HERE))
        out = pathlib.Path(args.out)
        out.mkdir(parents=True, exist_ok=True)
        print([str(p) for p in draw(out)])
