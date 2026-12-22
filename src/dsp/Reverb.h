// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <cmath>
#include <vector>

/**
    @file Reverb.h

    v1.15.1 "Space: reverb": the third effect on the summed voices, after the chorus and the echo
    and before GAIN and the soft clipper.

    A feedback delay network (FDN): eight delay lines whose outputs are mixed by an orthogonal
    matrix (the 8 x 8 Hadamard matrix scaled by 1/sqrt(8)) and fed back into the lines. Orthogonal
    means the mix keeps energy and favours no line, so the network's loss is set by the decay
    gains alone. Each line's loop is damped by a one-pole low-pass, and multiplied by a decay gain
    that makes the sound fall 60 dB in one decay time T60, whatever the line's length: a line of d
    seconds is multiplied by 10^(-3 d / T60) on each pass.

    SIZE sets T60 on a logarithmic scale, 0.4 s at 0% to 6 s at 100%, and scales every line's
    length by the same factor, 0.6 to 1.4, so a larger room rings longer and has longer
    reflections. The line lengths glide with SIZE (50 ms), so the taps move with it and a
    change does not click. DAMPING sets the low-pass's cutoff on a logarithmic scale too, from
    18 kHz at 0% to 1.5 kHz at 100%: each pass through the loop takes more from the highs, which
    therefore die sooner than the lows.

    The input is split across the lines (the even lines take the left channel, the odd lines the
    right, each at 0.35) and the output sums the even lines into the left and the odd lines into
    the right at 0.6. The two sides are made of different lines, so the tail is stereo.

    Each line is read at a fractional, moving point with the 4-point Hermite (Catmull-Rom) tap of
    Chorus.h and Echo.h. MIX adds the room to the dry sound, which keeps its full level (out =
    dry + MIX x room); MIX glides over 20 ms, linear like the chorus's, so moving it never clicks.

    MIX 0 skips the stage: the processor does not call process() while isActive() is false, so
    the output is v1.15.0's sample for sample. isActive() stays true while MIX fades to 0. When MIX
    rises again the room starts empty (v1.18.3): what the lines held before counts as silence
    until it has been written over (see start()), so nothing has to be cleared on the audio thread.

    The delay lines are allocated in prepare() for the longest line at the session's rate (any
    rate), rounded up to a power of two; nothing here allocates or locks on the audio thread.
    The tail is 2 T60 + 0.1 s: the time for the room to fall 120 dB after the input stops.
*/
struct ReverbSettings
{
    float size    = 0.5f;   // REVERB SIZE, 0..1: the decay time, 0.4 s to 6 s
    float damping = 0.4f;   // REVERB DAMPING, 0..1: how much sooner the highs die
    float mix     = 0.0f;   // REVERB MIX, 0..1: 0 skips the reverb
};

class FdnReverb
{
public:
    static constexpr int lines = 8;

    /** The lines' lengths at SIZE 0%, before the scale: co-prime-ish values, so the echoes do not line up. */
    static constexpr std::array<double, lines> baseDelayMs { 29.7, 37.1, 41.1, 43.7, 47.3, 53.9, 59.3, 67.1 };
    static constexpr double minScale = 0.6, maxScale = 1.4;

    /** The decay time T60 at SIZE 0% and 100%. */
    static constexpr double minT60 = 0.4, maxT60 = 6.0;

    /** The damping's low-pass cutoff at DAMPING 0% and 100%. */
    static constexpr double maxDampingHz = 18000.0, minDampingHz = 1500.0;

    /** The longest line at SIZE 100%. */
    static constexpr double maxDelaySeconds = 0.0671 * maxScale;

    static constexpr double tailMarginSeconds = 0.1;
    static constexpr double maxTailSeconds = 2.0 * maxT60 + tailMarginSeconds;

    /** The glides of SIZE (the taps move with it) and of DAMPING and MIX. */
    static constexpr double sizeGlideSeconds = 0.05;
    static constexpr double smoothingSeconds = 0.02;

    /** How often the decay gains and the damping are worked out, in samples. */
    static constexpr int updateInterval = 32;

    static constexpr float outputScale = 0.6f;   // the room's level: about -6 dB under the dry sound at MIX 100%
    static constexpr float inputScale = 0.35f;

    /** The Hermite tap reads two samples before and one after its point. */
    static constexpr int guardSamples = 4;

    /** The time for the room to fall 60 dB at this SIZE. */
    static double decaySeconds (float size) noexcept
    {
        return minT60 * std::pow (maxT60 / minT60, (double) juce::jlimit (0.0f, 1.0f, size));
    }

    /** How long the room rings after its input stops, to -120 dBFS, at these settings. */
    static double tailSeconds (const ReverbSettings& s) noexcept
    {
        return 2.0 * decaySeconds (s.size) + tailMarginSeconds;
    }

    /** The fast Walsh-Hadamard transform of eight values, scaled to be orthogonal (1/sqrt(8)). */
    static void hadamard (std::array<float, lines>& x) noexcept
    {
        constexpr size_t n = (size_t) lines;
        for (size_t h = 1; h < n; h *= 2)
            for (size_t i = 0; i < n; i += 2 * h)
                for (size_t j = i; j < i + h; ++j)
                {
                    const float a = x[j], b = x[j + h];
                    x[j] = a + b;
                    x[j + h] = a - b;
                }

        const float scale = 1.0f / std::sqrt ((float) lines);
        for (auto& v : x)
            v *= scale;
    }

    //==============================================================================
    /** Allocates the delay lines for this rate (message thread, audio stopped) and clears everything. */
    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        const auto longest = (size_t) std::ceil (maxDelaySeconds * sampleRate) + (size_t) guardSamples;
        size_t size = 1;
        while (size < longest)
            size <<= 1;
        for (auto& line : buffers)
            line.assign (size, 0.0f);
        mask = (int) size - 1;

        sizeValue.reset (sampleRate, sizeGlideSeconds);
        mixValue.reset (sampleRate, smoothingSeconds);
        dampingValue.reset (sampleRate, smoothingSeconds);
        reset();
    }

    /** Clears the lines and the damping's memory; the room starts empty. */
    void reset() noexcept
    {
        for (auto& line : buffers)
            std::fill (line.begin(), line.end(), 0.0f);
        lowpass.fill (0.0f);
        writeIndex = 0;
        written = mask + 1;   // all of it is silence
        fresh = false;
        samplesSinceUpdate = 0;
        sizeValue.setCurrentAndTargetValue (settings.size);
        dampingValue.setCurrentAndTargetValue (settings.damping);
        mixValue.setCurrentAndTargetValue (settings.mix);
        updateCoefficients();
    }

    /** Once per block, before isActive(): the knobs' new values, which the stage glides to. */
    void setSettings (const ReverbSettings& s) noexcept
    {
        // @code reverbDamping=s.damping
        settings.size    = juce::jlimit (0.0f, 1.0f, s.size);
        settings.damping = juce::jlimit (0.0f, 1.0f, s.damping);
        settings.mix     = juce::jlimit (0.0f, 1.0f, s.mix);
        // @end
        sizeValue.setTargetValue (settings.size);
        dampingValue.setTargetValue (settings.damping);
        mixValue.setTargetValue (settings.mix);
    }

    /** True while the room is audible or still fading out (MIX above 0, or its fade not yet done). */
    bool isActive() const noexcept
    {
        return settings.mix > 0.0f || mixValue.getCurrentValue() > 0.0f;
    }

    /** Reverberates a block of stereo samples in place. Call only while isActive(). */
    void process (float* left, float* right, int numSamples) noexcept
    {
        if (fresh)
            start();

        for (int n = 0; n < numSamples; ++n)
        {
            const float sizeNow = sizeValue.getNextValue();
            const float mixNow = mixValue.getNextValue();
            dampingValue.getNextValue();

            if (++samplesSinceUpdate >= updateInterval)
            {
                samplesSinceUpdate = 0;
                updateCoefficients();
            }

            const float inL = left[n], inR = right[n];

            std::array<float, lines> tap {};
            for (int i = 0; i < lines; ++i)
                tap[(size_t) i] = readFractional ((size_t) i, delaySamples ((size_t) i, sizeNow));

            // Damping, the decay, then the mix of the lines back into themselves.
            std::array<float, lines> feedback {};
            for (size_t i = 0; i < (size_t) lines; ++i)
            {
                lowpass[i] = (1.0f - dampingCoefficient) * tap[i] + dampingCoefficient * lowpass[i];
                feedback[i] = (float) decayGain[i] * lowpass[i];
            }
            hadamard (feedback);

            for (size_t i = 0; i < (size_t) lines; ++i)
            {
                const float input = (i % 2 == 0 ? inL : inR) * inputScale;
                buffers[i][(size_t) writeIndex] = input + feedback[i];
            }
            writeIndex = (writeIndex + 1) & mask;
            if (written <= mask)
                ++written;

            // @code reverbMix=mixNow
            const float wetL = outputScale * (tap[0] + tap[2] + tap[4] + tap[6]);
            const float wetR = outputScale * (tap[1] + tap[3] + tap[5] + tap[7]);
            left[n] = inL + mixNow * wetL;
            right[n] = inR + mixNow * wetR;
            // @end
        }

        if (settings.mix <= 0.0f && mixValue.getCurrentValue() <= 0.0f)
            fresh = true;   // faded out: the stage is skipped from here, and the room is empty when it comes back
    }

private:
    /** The first process() after a fade to 0: an empty room. Clearing the lines here would cost up to
        a megabyte of writes in one block, so only the few samples a tap can straddle are cleared, and
        readFractional() gives silence for anything older than this. */
    void start() noexcept
    {
        for (auto& line : buffers)
            for (int i = 1; i <= 2 * guardSamples; ++i)
                line[(size_t) ((writeIndex - i) & mask)] = 0.0f;
        lowpass.fill (0.0f);
        written = 0;
        fresh = false;
    }

    /** A line's length in samples at this SIZE: the base length, scaled from minScale to maxScale. */
    double delaySamples (size_t line, float size) const noexcept
    {
        // @code reverbSize=size
        const double scale = minScale + (maxScale - minScale) * (double) juce::jlimit (0.0f, 1.0f, size);
        const double samples = baseDelayMs[line] * 0.001 * sampleRate * scale;
        return juce::jlimit (1.0, (double) (mask + 1 - guardSamples), samples);
        // @end
    }

    /** The decay gains and the damping, from the glided values (every updateInterval samples). */
    void updateCoefficients() noexcept
    {
        const float size = sizeValue.getCurrentValue();
        const double t60 = decaySeconds (size);
        for (size_t i = 0; i < (size_t) lines; ++i)
            decayGain[i] = std::pow (1.0e-3, delaySamples (i, size) / (t60 * sampleRate));

        const double cutoff = maxDampingHz * std::pow (minDampingHz / maxDampingHz, (double) dampingValue.getCurrentValue());
        dampingCoefficient = (float) std::exp (-2.0 * juce::MathConstants<double>::pi * cutoff / sampleRate);
    }

    /** The sample that was written `delay` samples ago, read at a fractional point with a Hermite tap. */
    float readFractional (size_t line, double delay) const noexcept
    {
        if (delay > (double) (written + guardSamples))
            return 0.0f;   // from before start(): the room was off

        const double position = (double) writeIndex - delay;
        const double whole = std::floor (position);
        const float x = (float) (position - whole);
        const int i0 = (int) whole;
        const auto& buf = buffers[line];
        const float ym1 = buf[(size_t) ((i0 - 1) & mask)];
        const float y0 = buf[(size_t) (i0 & mask)];
        const float y1 = buf[(size_t) ((i0 + 1) & mask)];
        const float y2 = buf[(size_t) ((i0 + 2) & mask)];

        const float c1 = 0.5f * (y1 - ym1);
        const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
        const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
        return ((c3 * x + c2) * x + c1) * x + y0;
    }

    std::array<std::vector<float>, lines> buffers;
    std::array<float, lines> lowpass {};
    std::array<double, lines> decayGain {};
    float dampingCoefficient = 0.0f;
    int mask = 0;
    int writeIndex = 0;
    int samplesSinceUpdate = 0;
    int written = 0;      // samples written since start(), up to the lines' length
    bool fresh = false;   // the stage has faded out: the next process() starts with an empty room
    double sampleRate = 48000.0;

    ReverbSettings settings;
    juce::SmoothedValue<float> sizeValue, mixValue, dampingValue;
};
