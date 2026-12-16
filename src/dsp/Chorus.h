// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <cmath>
#include <vector>

/**
    @file Chorus.h

    v1.15.0 "Space": the chorus, the first of the effects on the summed voices (chorus -> echo,
    after CHARACTER and the LFO's tremolo, before GAIN and the soft clipper).

    Two delayed copies, one per side: each side is written into a delay line of its own and read
    back at a delay that moves between minDelaySeconds and maxDelaySeconds (5-25 ms). The delay
    is centreDelaySeconds (15 ms) plus DEPTH x sweepSeconds (10 ms) x the LFO, so DEPTH 0 holds
    both copies at 15 ms and DEPTH 100% sweeps them over the whole 5-25 ms span. One LFO phase
    drives both sides in quadrature: the left copy's delay follows its sine, the right copy's its
    cosine, 90 degrees apart, so whenever one copy's delay is lengthening the other's is near its
    turning point or shortening, and the two sides' pitches (the copies are Doppler-shifted by
    the moving delay, up to 2 pi x RATE x DEPTH x 10 ms: 31% at 5 Hz and 100%, 1.9% at the
    default 0.6 Hz and 50%) and comb notches move apart. A mono input (the voices at WIDTH 0)
    comes out wider the deeper the sweep: at DEPTH 0 the sides stay identical.

    RATE is 0.05-5 Hz. Each copy is read with one 4-point, third-order Hermite (Catmull-Rom) tap,
    as Feedback.h's comb is, for the same reasons: flat enough in level at every fractional
    position, and continuous in its slope as the read point moves, so the sweep neither flutters
    the copy's brightness nor rings.

    MIX crossfades each side from the dry signal to its copy: out = dry + MIX x (copy - dry). At
    MIX 100% the output is the two copies alone, at the dry level (a delayed copy loses nothing
    but the Hermite tap's slight treble loss: ChorusTests measures it within 0.5 dB). The
    crossfade is linear rather than equal-power on purpose: a sum of two signals scaled by
    1 - MIX and MIX is never steeper or louder than the louder of the two, so moving MIX never
    clicks and the chorus never pushes the soft clipper harder than the dry signal does (an
    equal-power fade peaks 3 dB above it at the comb's peaks). A broadband sound at MIX 50% sits
    about 3 dB under its MIX 0 power, the sum of the two halves' powers; its peaks do not move.

    Changes glide, so nothing steps: MIX over mixGlideSeconds (20 ms), RATE over rateGlideSeconds
    (50 ms, the LFO's phase stays continuous whatever the rate does), DEPTH over depthGlideSeconds
    (200 ms: the delay then moves at most 10 ms in 200 ms, a 5% pitch change, on top of the
    LFO's). The ramps are linear, so they end exactly on their targets. The LFO is a unit phasor,
    (cos, sin), turned by 2 pi x RATE / the sample rate every sample (four multiplies in double,
    the step's cosine and sine computed again only while RATE glides) and set back to length 1
    at the end of every block.

    MIX 0 skips the stage: the processor does not call process() while isActive() is false, so
    the output is v1.14's sample for sample. isActive() stays true while MIX fades to 0, and goes
    false once the fade has ended. While the stage is skipped nothing is written into the delay
    lines, so they hold old sound: when MIX leaves 0 again (and after prepare() or reset()) the
    lines are cleared and filled for primeSeconds (the longest delay and the tap's margin, 25 ms)
    with MIX held at 0 (the output is the dry signal exactly), and only then does MIX fade in,
    so the copies never replay what was playing before, nor fade in from a cleared line.

    The delay lines are allocated in prepare() for maxDelaySeconds at the session's rate (any
    rate: 4800 samples at 192 kHz, rounded up to a power of two, 8192); nothing here allocates or
    locks on the audio thread. The chorus adds at most 25 ms to the tail.
*/
struct ChorusSettings
{
    float rateHz = 0.6f;   // CHORUS RATE, 0.05..5 Hz
    float depth  = 0.5f;   // CHORUS DEPTH, 0..1
    float mix    = 0.0f;   // CHORUS MIX, 0..1: 0 skips the stage
};

class Chorus
{
public:
    static constexpr float minRateHz = 0.05f, maxRateHz = 5.0f;

    /** The copies' delay at DEPTH 0, and the centre of the sweep. */
    static constexpr double centreDelaySeconds = 0.015;

    /** The sweep at DEPTH 100%, either way from the centre: 15 ms +- 10 ms = 5..25 ms. */
    static constexpr double sweepSeconds = 0.010;
    static constexpr double minDelaySeconds = centreDelaySeconds - sweepSeconds;
    static constexpr double maxDelaySeconds = centreDelaySeconds + sweepSeconds;

    /** The Hermite tap reads one sample after its point and two before; the lines hold this many more than the longest delay. */
    static constexpr int tapMarginSamples = 4;

    /** The glides (linear ramps) of MIX, RATE and DEPTH. */
    static constexpr double mixGlideSeconds = 0.02;
    static constexpr double rateGlideSeconds = 0.05;
    static constexpr double depthGlideSeconds = 0.2;

    /** How long the lines are filled, MIX held at 0, before MIX fades in from 0: the longest delay. */
    static constexpr double primeSeconds = maxDelaySeconds;

    //==============================================================================
    /** Allocates the delay lines for this rate (message thread, audio stopped) and clears everything. */
    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        const auto longest = (size_t) std::ceil (maxDelaySeconds * sampleRate) + (size_t) tapMarginSamples;
        size_t size = 1;
        while (size < longest)
            size <<= 1;
        lineL.assign (size, 0.0f);
        lineR.assign (size, 0.0f);
        mask = (int) size - 1;

        centreSamples = (float) (centreDelaySeconds * sampleRate);
        sweepSamples  = (float) (sweepSeconds * sampleRate);
        primeSamples  = (int) std::ceil (primeSeconds * sampleRate) + tapMarginSamples;
        mix.reset (sampleRate, mixGlideSeconds);
        rate.reset (sampleRate, rateGlideSeconds);
        depth.reset (sampleRate, depthGlideSeconds);
        reset();
    }

    /** Clears the lines and starts them filling again (MIX fades in from 0 once they are full). */
    void reset() noexcept
    {
        std::fill (lineL.begin(), lineL.end(), 0.0f);
        std::fill (lineR.begin(), lineR.end(), 0.0f);
        writeIndex = 0;
        lfoSin = 0.0;   // the LFO starts at phase 0: the left copy at the centre, the right at its longest
        lfoCos = 1.0;
        mix.setCurrentAndTargetValue (0.0f);
        rate.setCurrentAndTargetValue (settings.rateHz);
        depth.setCurrentAndTargetValue (settings.depth);
        samplesToPrime = primeSamples;
    }

    /** Once per block, before isActive(): the knobs' new values, which the stage glides to. */
    void setSettings (const ChorusSettings& s) noexcept
    {
        const bool wasActive = isActive();
        // @code chorusDepth=s.depth
        settings.rateHz = juce::jlimit (minRateHz, maxRateHz, s.rateHz);
        settings.depth  = juce::jlimit (0.0f, 1.0f, s.depth);
        settings.mix    = juce::jlimit (0.0f, 1.0f, s.mix);
        // @end

        if (! wasActive && settings.mix > 0.0f)
        {
            reset();   // the lines hold whatever played before the stage was skipped
        }
        else
        {
            rate.setTargetValue (settings.rateHz);
            depth.setTargetValue (settings.depth);
        }

        if (samplesToPrime == 0)
            mix.setTargetValue (settings.mix);
    }

    /** False at MIX 0 (once any fade to 0 has ended): the stage is skipped. */
    bool isActive() const noexcept   { return settings.mix > 0.0f || mix.getCurrentValue() > 0.0f; }

    /** In place, on the stereo pair. Audio thread; allocates nothing. */
    void process (float* left, float* right, int numSamples) noexcept
    {
        if (! rate.isSmoothing())
            setLfoStep (rate.getTargetValue());

        for (int n = 0; n < numSamples; ++n)
        {
            if (samplesToPrime > 0)
            {
                --samplesToPrime;
                if (samplesToPrime == 0)
                    mix.setTargetValue (settings.mix);   // the lines are full: MIX fades in
            }

            const float mixNow = mix.getNextValue();
            const float width = depth.getNextValue() * sweepSamples;
            if (rate.isSmoothing())
                setLfoStep (rate.getNextValue());
            advanceLfo();
            const float delayL = centreSamples + width * (float) lfoSin;
            const float delayR = centreSamples + width * (float) lfoCos;

            const float dryL = left[n], dryR = right[n];
            lineL[(size_t) writeIndex] = dryL;
            lineR[(size_t) writeIndex] = dryR;
            // @code chorusMix=mixNow
            const float copyL = readDelay (lineL, delayL);
            const float copyR = readDelay (lineR, delayR);
            writeIndex = (writeIndex + 1) & mask;

            left[n]  = dryL + mixNow * (copyL - dryL);
            right[n] = dryR + mixNow * (copyR - dryR);
            // @end
        }

        // The rotation keeps the phasor's length to within rounding; once a block it is set back to 1.
        const double length = std::sqrt (lfoSin * lfoSin + lfoCos * lfoCos);
        lfoSin /= length;
        lfoCos /= length;
    }

private:
    /** The LFO's step: a rotation by 2 pi x `hz` / the rate per sample. */
    void setLfoStep (float hz) noexcept
    {
        // @code chorusRate=hz
        const double angle = juce::MathConstants<double>::twoPi * (double) hz / sampleRate;
        stepCos = std::cos (angle);
        stepSin = std::sin (angle);
        // @end
    }

    /** One sample on: (cos, sin) turned by the step, so the LFO costs four multiplies, not a sine and a cosine. */
    void advanceLfo() noexcept
    {
        const double c = lfoCos * stepCos - lfoSin * stepSin;
        lfoSin = lfoSin * stepCos + lfoCos * stepSin;
        lfoCos = c;
    }

    /** `line` at `delay` samples before the sample just written at writeIndex, Catmull-Rom between the four nearest. */
    float readDelay (const std::vector<float>& line, float delay) const noexcept
    {
        const float position = (float) writeIndex - delay;
        const float whole = std::floor (position);
        const float t = position - whole;
        const int i = (int) whole;
        const float xm1 = line[(size_t) ((i - 1) & mask)];
        const float x0  = line[(size_t) (i & mask)];
        const float x1  = line[(size_t) ((i + 1) & mask)];
        const float x2  = line[(size_t) ((i + 2) & mask)];
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * t + c2) * t + c1) * t + x0;
    }

    double sampleRate = 44100.0;
    ChorusSettings settings;
    juce::SmoothedValue<float> mix { 0.0f }, rate { 0.6f }, depth { 0.5f };

    std::vector<float> lineL = std::vector<float> (8, 0.0f), lineR = std::vector<float> (8, 0.0f);   // sized in prepare()
    int mask = 7, writeIndex = 0;
    int primeSamples = 0, samplesToPrime = 0;
    float centreSamples = 0.0f, sweepSamples = 0.0f;
    double lfoSin = 0.0, lfoCos = 1.0, stepSin = 0.0, stepCos = 1.0;   // the LFO, a unit phasor turned once a sample
};
