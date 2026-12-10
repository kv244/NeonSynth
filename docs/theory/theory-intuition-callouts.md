# Theory & Intuition Callout Boxes for *The DSP Behind NeonSynth* (v1.17.2)

Draft callout boxes, not yet in the book. Each is formatted for insertion into the chapter named under "Suggested placement"; check the section numbers against the book when placing them. They bridge NeonSynth's mathematics with psychoacoustics and filter and effects theory, drawing on *Audio Effects: Theory, Implementation and Application* by Joshua D. Reiss and Andrew P. McPherson (CRC Press, 2015). When a box goes into the book, credit that work in the box or in a reference line.

Checked against the source of v1.17.2: the chorus (`src/dsp/Chorus.h`), the reverb (`src/dsp/Reverb.h`), the filter (`src/dsp/CytomicSvf.h`) and the stereo width control (`src/plugin/Parameters.cpp`). Not checked: the grain window in box 7.

---

## 1. Critical Bandwidth: Beating, Roughness, and Sidebands

**Suggested placement:** Chapter 9 (§9.2–9.3) or Appendix B (*Modulation: sidebands, beats and FM*)

> **Theory & Intuition — Critical Bandwidth: Beating, Roughness, and Sidebands**
>
> Why does slow modulation sound like a rhythmic pulse while fast modulation changes timbre? When two frequency components sit within the ear's **critical bandwidth** (about 100 Hz at low frequencies, and roughly 15–20% of the band's centre frequency above about 500 Hz), the auditory system cannot separate them into distinct pitches and perceives a single tone with rhythmic **beating**. As the separation grows to a fraction of the critical bandwidth (roughness is strongest at about a quarter of it), the beating becomes too fast to follow and is heard as **roughness**: neither clean beating nor separate tones. Once a carrier pushes the sidebands ($f + f_{\text{car}}$, $|f - f_{\text{car}}|$) beyond the critical bandwidth, the ear resolves them as independent spectral components, and rhythm turns into metallic or harmonic timbre.

---

## 2. Spatial Hearing: ITD, ILD, and the Precedence Effect

**Suggested placement:** Chapter 16 (§16.1 *Pitch-dependent pan*) or Chapter 15 (§15.2 *Chorus*)

> **Theory & Intuition — Spatial Hearing: ITD, ILD, and the Precedence Effect**
>
> Human horizontal localization relies on two primary cues: the **Interaural Time Difference (ITD)**, used below roughly 1.6 kHz on the waveform's fine structure and reaching about 0.65 ms, and the **Interaural Level Difference (ILD)**, caused by head shadowing at higher frequencies and reaching about 20 dB. Under the **precedence effect**, when two copies of a sound arrive within about 1 ms of each other up to the echo threshold, they fuse into a single perceived event anchored to the earlier arrival. NeonSynth's pitch-based pan (STEREO WIDTH, which pans notes by pitch up to hard left or right two octaves from middle C) works by level difference between the channels. Its chorus sweeps two copies around 15 ms (5 to 25 ms in all), well below the echo threshold, and the two quadrature copies widen the sound without splitting into separate echoes.

---

## 3. Delay Perception: Comb Pitch, Chorus, and Echo

**Suggested placement:** Chapter 15 (§15.3 *The echo as a feedback comb*)

> **Theory & Intuition — Delay Perception: Comb Pitch, Chorus, and Echo**
>
> The same delay structure produces three distinct perceptual regimes, depending on the delay's length:
>
> - **Short delays (a few milliseconds):** Uniformly spaced peaks and notches impose a discernible **resonant pitch**, like a variable-length tube (especially with feedback). This is why NeonSynth's `→ DELAY` comb rings at the note's pitch, and why `ECHO` turns into a metallic comb at `TIME` 2–5 ms.
> - **Medium delays (roughly 5–30 ms):** The copy is no longer heard as a comb but is not yet a separate event, and the sound thickens into the ensemble feel of **chorus**. NeonSynth's chorus sweeps 5 to 25 ms.
> - **Long delays ($\ge 40\text{ ms}$ in rooms; $100\text{ ms}+$ in effects):** The delay crosses the echo threshold and is heard as discrete **repeats in time**.

---

## 4. Six Filter Views and IIR vs. FIR Tradeoffs

**Suggested placement:** Chapter 12 (§12.1 *Topology-preserving state-variable filter*) or Appendix A (*Filters as difference equations*)

> **Theory & Intuition — Six Filter Views and IIR vs. FIR Tradeoffs**
>
> Any linear time-invariant digital filter can be viewed through six equivalent representations: (1) the difference equation, (2) the time- or $Z$-domain block diagram, (3) the impulse response $h[n]$, (4) the transfer function $H(z)$, (5) the poles, zeros, and gain, and (6) the magnitude and phase response. **IIR filters**, like NeonSynth's two-pole state-variable filter (`CytomicSvf`), reach steep slopes with little computation and no added latency, at the cost of **nonlinear phase**. **FIR filters**, like the two 181-tap linear-phase filters around CHARACTER's oversampled stage, can keep the waveform's shape, with a fixed delay of $(K-1)/2$ samples (CHARACTER reports 60 at the base rate), but need many taps for a steep cutoff. Even with the trapezoidal (bilinear) transform and a prewarped cutoff, a discrete-time IIR filter still departs from its continuous-time analog prototype near Nyquist.

---

## 5. Two-Tone Intermodulation and Pre/Post Filtering

**Suggested placement:** Chapter 14 (§14.1 *CHARACTER*) and Chapter 12 (§12.4 *Pre-filter ADAA drive*)

> **Theory & Intuition — Two-Tone Intermodulation and Pre/Post Filtering**
>
> Passing two simultaneous frequencies, $\sin(2\pi f_1 t) + \sin(2\pi f_2 t)$, through a nonlinearity (even as simple as $f(x) = x^2$) generates **intermodulation distortion (IMD)** at the sum and difference frequencies ($f_1 \pm f_2$). This explains why `CHARACTER`, which sits after the 16-voice sum, creates cross-note intermodulation on chords, which the per-voice `FOLD` and `DRIVE` cannot. In a chain with a nonlinearity, filtering **before** it removes the high frequencies that would otherwise intermodulate into harsh products, while filtering **after** it tames the upper harmonics the nonlinearity has already made. NeonSynth's filter `DRIVE` is a saturating nonlinearity with first-order ADAA applied ahead of the resonance, so the harmonics it makes meet the resonant peak.

---

## 6. Why Exact Fractional Delay Is Impossible in Real Time

**Suggested placement:** Chapter 7 (§7.2 *Catmull–Rom*) or Chapter 13 (§13.5 *→ DELAY*)

> **Theory & Intuition — Why Exact Fractional Delay Is Impossible in Real Time**
>
> Discrete audio exists only at integer sample indices $n$, so a fractional sample such as $x[0.5]$ is not stored. Exact **sinc reconstruction** of a fractional offset needs a sum over the whole infinite signal ($n = -\infty$ to $\infty$), which cannot be done in real time. At the other extreme, **zeroth-order (nearest-neighbour)** lookup makes abrupt jumps and audible **zipper noise** whenever a delay moves. Four-point, third-order **Catmull–Rom (Hermite)** interpolation is the practical middle: it is cheap, it is smooth when the delay moves, and it has no feedback of its own, at the price of some treble loss toward Nyquist. NeonSynth uses it in its resampler, comb, chorus, echo and reverb.

---

## 7. Windowing: Main Lobe Width vs. Sidelobe Height

**Suggested placement:** Chapter 8 (§8.1 *Granular synthesis*) and Chapter 18 (*Displays and measurement*)

> **Theory & Intuition — Windowing: Main Lobe Width vs. Sidelobe Height**
>
> Truncating a signal abruptly with a rectangular window creates spectral **sidelobes**, so energy from one frequency bleeds into neighbouring bins. Tapering the edges with a smooth window, such as Hann, Hamming, Blackman, or NeonSynth's polynomial bell $[4u(1 - u)]^2$, suppresses the leakage, but always trades away frequency precision by widening the **main lobe**.

---

## 8. Room Acoustics: Echo Density and Moorer's Loop

**Suggested placement:** Chapter 15 (§15.9 *The reverb*)

> **Theory & Intuition — Room Acoustics: Echo Density and Moorer's Loop**
>
> Real reverberation is not a fixed-interval echo. Once the **echo density** rises to roughly a thousand reflections per second (Schroeder's classic rule of thumb), the ear stops hearing individual reflections and fuses them into a smooth decay tail. Delay lengths that share no common factors keep the reflections from lining up, which prevents periodic, metallic **flutter echoes**, and a **low-pass filter inside each feedback loop** (as in Moorer's reverberator) models the absorption of high frequencies by air and room surfaces. NeonSynth's eight-line Hadamard FDN has base lengths from 29.7 to 67.1 ms, scaled by 0.6 to 1.4 with SIZE, and a one-pole low-pass in each line (18 kHz down to 1.5 kHz with DAMPING), so the highs die away faster than the lows as the tail decays.
