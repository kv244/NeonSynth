// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.
//
// The six kernel sets (VolterraCharacters::build) and the pruned (diagonal) Volterra sum
// (VolterraCore::process) are ported from VolterraFilter (Source/VolterraPresets.h and
// Source/PrunedVolterraFilter.h), which is under the MIT licence; its notice follows, as
// that licence requires:
//
//   MIT License
//
//   Copyright (c) 2026 Razvan Julian Petrescu
//
//   Permission is hereby granted, free of charge, to any person obtaining a copy
//   of this software and associated documentation files (the "Software"), to deal
//   in the Software without restriction, including without limitation the rights
//   to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
//   copies of the Software, and to permit persons to whom the Software is
//   furnished to do so, subject to the following conditions:
//
//   The above copyright notice and this permission notice shall be included in all
//   copies or substantial portions of the Software.
//
//   THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
//   IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
//   FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
//   AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
//   LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
//   OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
//   SOFTWARE.

#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

/**
    @file Volterra.h

    CHARACTER: a nonlinear stage with memory, once for the whole synth, after the
    voices are summed and before the tremolo and the output gain.

        y[n] = sum h1[i] x[n-i]  +  sum h2[i] x[n-i] |x[n-i]|  +  sum h3[i] x[n-i]^3,   i = 0..63

    h1 alone is a 64-tap FIR filter; h2 and h3 bend the signal, each through its own 64 taps of
    memory, so the bending depends on frequency. x|x| and x^3 are both odd functions, so the
    whole stage is odd: a sine comes out with odd harmonics only (h2 gives 3rd, 5th, 7th ...
    falling off as 1/n^3; h3 gives the 3rd alone), and a mix of tones gets odd-order products.
    It cannot make a sub-octave or a 2nd harmonic from a sine, whatever the kernel's names say.

    The cubic term triples the bandwidth, so the sum runs at 3x the sample rate, between two
    181-tap linear-phase FIR filters (polyphase, cutoff at the base rate's Nyquist): 60 samples
    of latency at any sample rate. The dry signal is delayed by the same 60 samples, so a
    partial MIX does not comb-filter.

    MIX at 0 skips the stage altogether (the processor does not call it): no delay, no change,
    no CPU. Switching MIX between 0 and above crossfades over 10 ms between the undelayed and the
    delayed signal, as FOLD does; changing CHARACTER crossfades the kernels over 10 ms.

    Audio thread only (prepare aside); no allocation, no locks.
*/

/** One set of the three 64-tap kernels. */
struct VolterraKernels
{
    static constexpr int memory = 64;   // taps per kernel, as VolterraFilter has
    alignas (32) std::array<float, memory> h1 {};
    alignas (32) std::array<float, memory> h2 {};
    alignas (32) std::array<float, memory> h3 {};
};

namespace VolterraCharacters
{
    /** The CHARACTER choices, in VolterraFilter's order (D5): final once shipped. */
    inline constexpr int count = 6;
    inline constexpr std::array<const char*, count> names { "Analog Warmth", "Tape Slap", "Glass Harmonic",
                                                            "Metallic Klang", "Sub Octave", "Bitecrusher" };

    /**
        The kernels exactly as VolterraPresets::build() makes them (the same float arithmetic,
        so the same values), before NeonSynth's level matching.
    */
    inline VolterraKernels build (int index) noexcept
    {
        VolterraKernels k;
        constexpr int memory = VolterraKernels::memory;
        const auto at = [] (int m) { return (size_t) m; };
        switch (index)
        {
            case 0:   // Analog Warmth: tube-style, a gentle low-pass with a little x|x| and a compressing x^3
            {
                float v1 = 1.0f, v2 = 0.04f, v3 = -0.025f;
                for (int m = 0; m < memory; ++m)
                {
                    k.h1[at (m)] = v1; k.h2[at (m)] = v2; k.h3[at (m)] = v3;
                    v1 *= 0.88f; v2 *= 0.72f; v3 *= 0.65f;
                }
                break;
            }
            case 1:   // Tape Slap: a slow linear smear, soft symmetric x^3 with memory
            {
                float v1 = 0.85f, v2 = 0.012f, v3 = -0.055f;
                for (int m = 0; m < memory; ++m)
                {
                    k.h1[at (m)] = v1; k.h2[at (m)] = v2; k.h3[at (m)] = v3;
                    v1 *= 0.97f; v2 *= 0.60f; v3 *= 0.92f;
                }
                break;
            }
            case 2:   // Glass Harmonic: a sparse comb (every 8th tap) and a touch of both nonlinear terms
            {
                constexpr int combPeriod = 8;
                float combAmp = 0.70f;
                for (int m = 0; m < memory; ++m)
                {
                    if (m % combPeriod == 0)
                    {
                        k.h1[at (m)] = combAmp;
                        combAmp *= 0.82f;
                    }
                }
                float v2 = 0.008f, v3 = 0.012f;
                for (int m = 0; m < memory; ++m)
                {
                    k.h2[at (m)] = v2; k.h3[at (m)] = v3;
                    v2 *= 0.10f; v3 *= 0.10f;
                }
                break;
            }
            case 3:   // Metallic Klang: alternating signs in all three kernels
            {
                float env1 = 0.75f, env2 = 0.06f, env3 = 0.04f;
                for (int m = 0; m < memory; ++m)
                {
                    const float s1 = (m % 2 == 0) ? 1.0f : -1.0f;
                    const float s2 = (m % 3 == 0) ? 1.0f : (m % 3 == 1) ? -0.5f : 0.25f;
                    const float s3 = (m % 2 == 0) ? 1.0f : -0.7f;
                    k.h1[at (m)] = s1 * env1;
                    k.h2[at (m)] = s2 * env2;
                    k.h3[at (m)] = s3 * env3;
                    env1 *= 0.91f; env2 *= 0.88f; env3 *= 0.86f;
                }
                break;
            }
            case 4:   // Sub Octave: a strong x|x| term with slow decay
            {
                float v1 = 0.60f, v2 = 0.18f, v3 = -0.04f;
                for (int m = 0; m < memory; ++m)
                {
                    k.h1[at (m)] = v1; k.h2[at (m)] = v2; k.h3[at (m)] = v3;
                    v1 *= 0.75f; v2 *= 0.80f; v3 *= 0.70f;
                }
                break;
            }
            case 5:   // Bitecrusher: a large expanding x^3 (designed against a hard clip at +-1)
            {
                float v1 = 1.0f, v2 = -0.015f, v3 = 0.12f;
                for (int m = 0; m < memory; ++m)
                {
                    k.h1[at (m)] = v1; k.h2[at (m)] = v2; k.h3[at (m)] = v3;
                    v1 *= 0.60f; v2 *= 0.50f; v3 *= 0.78f;
                }
                break;
            }
            default:  // as VolterraFilter: the identity
                k.h1[0] = 1.0f;
                break;
        }
        return k;
    }

    /**
        NeonSynth's level matching: 1 / (the sum of h1), so the linear path passes low
        frequencies at unity. VolterraFilter's kernels have DC gains from 0.39 (Metallic Klang)
        to 24 (Tape Slap); unmatched, MIX would be mostly a volume control. All three kernels are
        scaled by the same factor, so each set bends a given input level just as it was
        designed to, relative to its own fundamental.
    */
    inline double levelScale (const VolterraKernels& k) noexcept
    {
        double sum = 0.0;
        for (const float h : k.h1)
            sum += (double) h;
        return 1.0 / sum;
    }

    /** The kernels the stage plays: build (index), times levelScale. */
    inline VolterraKernels levelMatched (int index) noexcept
    {
        auto k = build (index);
        const double scale = levelScale (k);
        for (size_t m = 0; m < (size_t) VolterraKernels::memory; ++m)
        {
            k.h1[m] = (float) (scale * (double) k.h1[m]);
            k.h2[m] = (float) (scale * (double) k.h2[m]);
            k.h3[m] = (float) (scale * (double) k.h3[m]);
        }
        return k;
    }

    /** The six level-matched sets, made once. */
    inline const std::array<VolterraKernels, count>& table() noexcept
    {
        static const std::array<VolterraKernels, count> sets { levelMatched (0), levelMatched (1), levelMatched (2),
                                                               levelMatched (3), levelMatched (4), levelMatched (5) };
        return sets;
    }
}

/**
    The pruned Volterra sum for one channel at one rate (VolterraFilter's PrunedVolterraFilter,
    without its hard clip at +-1: NeonSynth's output soft clipper comes later).

    The three histories (x, x|x| and x^3) are kept newest first and twice over, so the newest 64
    are always contiguous, and summed as eight interleaved partial sums: a fixed order (the same
    result on every machine and compiler) that the compiler can still turn into SIMD.
*/
class VolterraCore
{
public:
    static constexpr int memory = VolterraKernels::memory;

    void reset() noexcept
    {
        xs.fill (0.0f);
        qs.fill (0.0f);
        cs.fill (0.0f);
        pos = 0;
    }

    float process (float x, const VolterraKernels& k) noexcept
    {
        pos = (pos + (size_t) memory - 1) & ((size_t) memory - 1);   // moves backwards: newest first
        const float q = x * std::abs (x);
        const float c = x * x * x;
        xs[pos] = x;  xs[pos + (size_t) memory] = x;
        qs[pos] = q;  qs[pos + (size_t) memory] = q;
        cs[pos] = c;  cs[pos + (size_t) memory] = c;

        const float* xp = xs.data() + pos;
        const float* qp = qs.data() + pos;
        const float* cp = cs.data() + pos;
        std::array<float, lanes> s {};
        for (size_t i = 0; i < (size_t) memory; i += lanes)
            for (size_t j = 0; j < lanes; ++j)
            {
                s[j] += k.h1[i + j] * xp[i + j];
                s[j] += k.h2[i + j] * qp[i + j];
                s[j] += k.h3[i + j] * cp[i + j];
            }
        const float y = ((s[0] + s[1]) + (s[2] + s[3])) + ((s[4] + s[5]) + (s[6] + s[7]));

        // As VolterraFilter does: anything non-finite clears the memory rather than ringing on.
        if (! std::isfinite (y))
        {
            reset();
            return 0.0f;
        }
        return y;
    }

private:
    static constexpr size_t lanes = 8;
    using History = std::array<float, 2 * (size_t) memory>;
    alignas (32) History xs {};
    alignas (32) History qs {};
    alignas (32) History cs {};
    size_t pos = 0;
};

/**
    The whole CHARACTER stage, for up to two channels: 3x oversampling around VolterraCore,
    the kernel crossfade, MIX with its delayed dry path, and a DC blocker on the processed path
    (asymmetric waves can come out of x|x| with an offset).
*/
class VolterraStage
{
public:
    static constexpr int oversampling = 3;
    static constexpr int filterTaps = 181;                                  // per filter, at the 3x rate
    static constexpr int latencySamples = (filterTaps - 1) / oversampling;  // both filters: 180 samples at 3x = 60
    static constexpr int maxChannels = 2;

    /** Kernel and MIX changes glide over 10 ms, and so does switching the stage in or out. */
    static constexpr double smoothingSeconds = 0.01;

    /** The processed path's DC blocker: a one-pole high-pass at about 10 Hz, as FOLD's. */
    static constexpr float dcBlockerHz = 10.0f;

    /** Inputs are limited to +-8 (+18 dBFS; 16 loud voices reach about +12): the cubic stays bounded, and a NaN becomes 0. */
    static constexpr float maxInput = 8.0f;

    void prepare (double sampleRate) noexcept
    {
        mix.reset (sampleRate, smoothingSeconds);
        engage.reset (sampleRate, smoothingSeconds);
        mix.setCurrentAndTargetValue (pendingMix);
        engage.setCurrentAndTargetValue (pendingMix > 0.0f ? 1.0f : 0.0f);
        fadeLength = juce::jmax (1, juce::roundToInt (sampleRate * smoothingSeconds));
        fadeLeft = 0;
        active = target = custom ? customKernels : VolterraCharacters::table()[(size_t) character];
        dcCoefficient = 1.0f - juce::MathConstants<float>::twoPi * dcBlockerHz / (float) sampleRate;
        tables();   // made here, on the message thread, not in the first audio block
        clear();
    }

    /** Clears the memory and the filters (a host's reset, before an offline render), keeping the settings. */
    void reset() noexcept
    {
        clear();
        mix.setCurrentAndTargetValue (pendingMix);
        engage.setCurrentAndTargetValue (pendingMix > 0.0f ? 1.0f : 0.0f);
        active = target;
        fadeLeft = 0;
    }

    /** MIX, 0..1, once per block. */
    void setMix (float mixAmount) noexcept
    {
        const float newMix = juce::jlimit (0.0f, 1.0f, mixAmount);
        if (newMix > 0.0f && ! isActive())
        {
            // Coming in from off: start from silence, not from whatever was left the last time,
            // and with the kernels chosen now (there is nothing to crossfade from).
            clear();
            active = target;
            fadeLeft = 0;
        }
        pendingMix = newMix;
        mix.setTargetValue (newMix);
        engage.setTargetValue (newMix > 0.0f ? 1.0f : 0.0f);
    }

    /** CHARACTER, 0..5, once per block: a change crossfades the kernels over 10 ms. */
    void setCharacter (int characterIndex) noexcept
    {
        // @code characterType=characterIndex:index
        const int index = juce::jlimit (0, VolterraCharacters::count - 1, characterIndex);
        if (index == character && ! custom)
            return;
        character = index;
        custom = false;
        startFade (VolterraCharacters::table()[(size_t) index]);
        // @end
    }

    /** Tests: plays these kernels instead of a CHARACTER (crossfading to them like a CHARACTER
        change), until setCharacter() chooses another. */
    void setKernels (const VolterraKernels& kernels) noexcept
    {
        custom = true;
        customKernels = kernels;
        startFade (customKernels);
    }

    /** False once MIX has been at 0 for 10 ms: the caller skips process() altogether. */
    bool isActive() const noexcept   { return engage.isSmoothing() || engage.getTargetValue() > 0.0f; }

    /** In place, on `numChannels` (1 or 2) channels of `numSamples`. */
    void process (float* const* channels, int numChannels, int numSamples) noexcept
    {
        const int nch = juce::jmin (numChannels, maxChannels);
        for (int n = 0; n < numSamples; ++n)
        {
            if (fadeLeft > 0)
                stepFade();
            const float m = mix.getNextValue();
            const float e = engage.getNextValue();
            for (int ch = 0; ch < nch; ++ch)
            {
                float& sample = channels[ch][n];
                sample = channelState[(size_t) ch].process (sample, active, m, e, dcCoefficient);
            }
        }
    }

    /** The 3x filter's taps (tests, and the up and down filters' own tables). */
    static const std::array<double, (size_t) filterTaps>& lowPassTaps() noexcept
    {
        static const auto taps = makeLowPass();
        return taps;
    }

private:
    // ── The 3x filters ────────────────────────────────────────────────────────
    // One Kaiser-windowed sinc (181 taps, beta 9.5, cutoff 0.15 of the 3x rate = 0.45 of the
    // base rate): flat to 0.4 of the base rate (19.2 kHz at 48 kHz, within 0.001 dB; -0.14 dB at
    // 20 kHz), and down 89 dB from the base rate's Nyquist up. A steep filter, because whatever
    // the cubic puts above Nyquist must not fold back down: the plan's -80 dB alias budget.
    static constexpr double kaiserBeta = 9.5;
    static constexpr double cutoff = 0.15;   // cycles per sample at the 3x rate

    // sin (pi x), I0 and the window, computed here rather than with std::sin: the taps, and so
    // the audio, are then the same on every platform's maths library (as Sculpt.h does).
    static double sinPi (double x) noexcept
    {
        x -= 2.0 * std::floor (0.5 * (x + 1.0));   // -1 .. 1
        const double r = juce::MathConstants<double>::pi * x;
        double term = r, total = r;
        for (int k = 1; k < 24; ++k) { term *= -r * r / (double) ((2 * k) * (2 * k + 1)); total += term; }
        return total;
    }
    static double besselI0 (double x) noexcept
    {
        double term = 1.0, total = 1.0;
        for (int k = 1; k < 50; ++k) { term *= (0.5 * x / (double) k) * (0.5 * x / (double) k); total += term; }
        return total;
    }
    static std::array<double, (size_t) filterTaps> makeLowPass() noexcept
    {
        std::array<double, (size_t) filterTaps> h {};
        constexpr double centre = 0.5 * (double) (filterTaps - 1);
        double sum = 0.0;
        for (int k = 0; k < filterTaps; ++k)
        {
            const double t = (double) k - centre;
            const double sinc = t == 0.0 ? 2.0 * cutoff : sinPi (2.0 * cutoff * t) / (juce::MathConstants<double>::pi * t);
            const double r = t / centre;
            const double window = besselI0 (kaiserBeta * std::sqrt (std::max (0.0, 1.0 - r * r))) / besselI0 (kaiserBeta);
            h[(size_t) k] = sinc * window;
            sum += h[(size_t) k];
        }
        for (auto& tap : h)
            tap /= sum;   // unity at DC
        return h;
    }

    // Up: three phases of 61, 60 and 60 taps, padded to 64 and scaled by 3 (zero-stuffing
    // keeps a third of the energy). Down: all 181 taps, padded to 192, newest first.
    static constexpr size_t upLength = 64;
    static constexpr size_t downLength = 192;
    struct Tables
    {
        alignas (32) std::array<std::array<float, upLength>, (size_t) oversampling> up {};
        alignas (32) std::array<float, downLength> down {};
    };
    static const Tables& tables() noexcept
    {
        static const Tables t = []
        {
            Tables made;
            const auto& h = lowPassTaps();
            for (size_t k = 0; k < (size_t) filterTaps; ++k)
            {
                made.up[k % (size_t) oversampling][k / (size_t) oversampling] = (float) ((double) oversampling * h[k]);
                made.down[k] = (float) h[k];
            }
            return made;
        }();
        return t;
    }

    /** Dot product of `n` (a multiple of 8) floats as eight interleaved partial sums: fixed order, SIMD-friendly. */
    static float dot (const float* a, const float* b, size_t n) noexcept
    {
        std::array<float, 8> s {};
        for (size_t i = 0; i < n; i += 8)
            for (size_t j = 0; j < 8; ++j)
                s[j] += a[i + j] * b[i + j];
        return ((s[0] + s[1]) + (s[2] + s[3])) + ((s[4] + s[5]) + (s[6] + s[7]));
    }

    // ── One channel ───────────────────────────────────────────────────────────
    struct Channel
    {
        // Base-rate input, newest first and twice over: the up filter reads its newest 64, and
        // the dry path takes the sample `latencySamples` back from the same history.
        alignas (32) std::array<float, 2 * upLength> input {};
        alignas (32) std::array<float, 2 * downLength> high {};   // the 3x-rate processed signal, newest first
        size_t inputPos = 0, highPos = 0;
        VolterraCore core;
        float dcIn = 0.0f, dcOut = 0.0f;

        void clear() noexcept
        {
            input.fill (0.0f);
            high.fill (0.0f);
            inputPos = highPos = 0;
            core.reset();
            dcIn = dcOut = 0.0f;
        }

        float process (float x, const VolterraKernels& k, float mixAmount, float engageAmount, float dcPole) noexcept
        {
            // |x| <= maxInput, and a NaN (which fails every comparison) becomes 0.
            const float limited = std::abs (x) <= maxInput ? x : (x > 0.0f ? maxInput : (x < 0.0f ? -maxInput : 0.0f));

            inputPos = (inputPos + upLength - 1) & (upLength - 1);
            input[inputPos] = limited;
            input[inputPos + upLength] = limited;
            const float* recentInput = input.data() + inputPos;   // [0] is this sample

            const auto& t = tables();
            float decimated = 0.0f;
            for (size_t phase = 0; phase < (size_t) oversampling; ++phase)
            {
                const float up = dot (t.up[phase].data(), recentInput, upLength);
                const float v = core.process (up, k);
                highPos = (highPos + downLength - 1) % downLength;
                high[highPos] = v;
                high[highPos + downLength] = v;
                if (phase == 0)   // the output keeps the 3x samples that line up with the input's
                    decimated = dot (t.down.data(), high.data() + highPos, downLength);
            }

            dcOut = decimated - dcIn + dcPole * dcOut;
            dcIn = decimated;
            // @code characterMix=mixAmount
            const float wet = dcOut;

            const float dry = recentInput[(size_t) latencySamples];
            const float processed = dry + mixAmount * (wet - dry);
            return x + engageAmount * (processed - x);
            // @end
        }
    };

    void clear() noexcept
    {
        for (auto& c : channelState)
            c.clear();
    }

    void startFade (const VolterraKernels& to) noexcept
    {
        from = active;   // from wherever a fade in progress has got to
        target = to;
        fadeLeft = fadeLength;
    }

    /** One base-rate sample of the kernel crossfade (shared by both channels). y is linear in the
        kernels, so blending them is the same as blending the two outputs, for one sum's cost. */
    void stepFade() noexcept
    {
        --fadeLeft;
        if (fadeLeft == 0)
        {
            active = target;
            return;
        }
        const float a = 1.0f - (float) fadeLeft / (float) fadeLength;
        for (size_t m = 0; m < (size_t) VolterraKernels::memory; ++m)
        {
            active.h1[m] = from.h1[m] + a * (target.h1[m] - from.h1[m]);
            active.h2[m] = from.h2[m] + a * (target.h2[m] - from.h2[m]);
            active.h3[m] = from.h3[m] + a * (target.h3[m] - from.h3[m]);
        }
    }

    std::array<Channel, (size_t) maxChannels> channelState {};
    VolterraKernels active = VolterraCharacters::table()[0], target = active, from = active, customKernels;
    int character = 0;
    bool custom = false;
    int fadeLength = 480, fadeLeft = 0;
    float pendingMix = 0.0f;
    juce::SmoothedValue<float> mix { 0.0f }, engage { 0.0f };
    float dcCoefficient = 0.9987f;
};
