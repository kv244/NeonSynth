# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
"""Figure 2.1 of the companion book (§2.3): why a partial above Nyquist folds.

- Left: cosines at 18 and 30 kHz, sampled at 48 kHz. Their samples are the same numbers.
- Right: the frequency heard for every frequency from 0 to 96 kHz, the folding formula of §M3.3
  (eq. fold), |f - m Fs| with m = round(f / Fs).

Drawn from the formulas, not from audio. Before drawing, the script checks the two sets of samples
against each other and every number of the table in §2.3. Run from the repository root:

    python3 docs/figures/aliasing_samples.py [out_dir]     (default docs/theory/images)

Writes aliasing-samples (.svg and .png).
"""
import sys
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
import figstyle as fs  # noqa: E402

FS = 48.0                                     # kHz
TABLE = {18: 18, 24: 24, 25: 23, 30: 18, 47: 1, 48: 0, 50: 2, 66: 18}   # §2.3: generated -> heard


def heard(f):
    return np.abs(f - FS * np.round(f / FS))


def check():
    n = np.arange(4800)
    for f, alias in TABLE.items():
        assert abs(heard(f) - alias) < 1e-9, (f, heard(f))
        assert np.allclose(np.cos(2 * np.pi * f * n / FS), np.cos(2 * np.pi * alias * n / FS), atol=1e-8), f
    # a sine comes back turned over from an odd fold
    assert np.allclose(np.sin(2 * np.pi * 30 * n / FS), -np.sin(2 * np.pi * 18 * n / FS), atol=1e-8)


def main():
    check()
    out = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(__file__).resolve().parent.parent / "theory" / "images"
    fig = fs.figure(66)

    ax = fig.add_axes([0.075, 0.17, 0.435, 0.70])
    n = np.arange(9)
    t = np.linspace(0, 8, 2001)
    ax.axhline(0, color=fs.LIGHT, lw=0.6, zorder=0)
    ax.plot(t, np.cos(2 * np.pi * 30 * t / FS), color=fs.AMBER, lw=1.0, ls=(0, (4, 2)), label="30 kHz")
    ax.plot(t, np.cos(2 * np.pi * 18 * t / FS), color=fs.ACCENT, lw=1.5, label="18 kHz")
    ax.plot(n, np.cos(2 * np.pi * 18 * n / FS), "o", color=fs.INK, ms=4.5, label="samples", zorder=5)
    ax.set_xlim(-0.2, 8.2)
    ax.set_ylim(-1.12, 1.5)
    ax.set_yticks([-1, 0, 1])
    ax.set_xticks(n)
    ax.set_xlabel("Sample number (48 kHz)")
    ax.set_title("a. Two tones, one set of samples", loc="left")
    ax.legend(loc="upper center", ncol=3, frameon=False, borderaxespad=0.1, handlelength=1.8, columnspacing=1.2)

    ax = fig.add_axes([0.605, 0.17, 0.375, 0.70])
    ax.axvspan(0, FS / 2, color=fs.LIGHT, alpha=0.5, lw=0)
    ax.plot([0, 24, 48, 72, 96], [0, 24, 0, 24, 0], color=fs.INK, lw=1.3)
    ax.plot([18, 66], [18, 18], color=fs.GREY, lw=0.7, ls=":")
    ax.plot([30, 66], [18, 18], "s", color=fs.AMBER, ms=4.5)
    ax.plot([18], [18], "o", color=fs.ACCENT, ms=5)
    for f in (18, 30, 66):
        ax.plot([f, f], [0, 18], color=fs.GREY, lw=0.7, ls=":")
        ax.text(f + 1.2, 1.0, str(f), fontsize=8.5, color=fs.INK)
    ax.plot([24, 24], [0, 29], color=fs.GREY, lw=0.8, ls="--", zorder=0)
    ax.text(25.5, 26.2, "Nyquist, 24 kHz", fontsize=8.5)
    ax.set_xlim(0, 96)
    ax.set_ylim(0, 29)
    ax.set_xticks([0, 24, 48, 72, 96])
    ax.set_yticks([0, 6, 12, 18, 24])
    ax.set_xlabel("Frequency generated (kHz)")
    ax.set_ylabel("Frequency heard (kHz)")
    ax.set_title("b. The fold", loc="left")
    print(*fs.save(fig, out, "aliasing-samples"))


if __name__ == "__main__":
    main()
