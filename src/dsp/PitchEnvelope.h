// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <algorithm>
#include <cmath>

/**
    @file PitchEnvelope.h

    v1.15.0 "Space": the per-voice pitch envelope, decay-only. Each note starts AMOUNT semitones
    away from its pitch and falls back exponentially,

        offset(t) = AMOUNT x exp (-t / tau),   tau = DECAY / ln 1000,

    so the offset is 60 dB down (a thousandth of AMOUNT) when DECAY has passed: at AMOUNT +48,
    under 5 cents. A new note restarts it; a legato step (LEGATO, or a sequencer SLIDE step)
    does not, so a slide carries on with whatever is left of the drop.

    The voice multiplies its pitch ratio (the LFO, the bend and vibrato, and GLIDE) by
    ratio() = 2^(offset / 12), so it reaches all four sources and everything that follows the
    pitch (FM's oscillator and, with TRACK on, the ring's carrier; the feedback comb's length;
    the grains). The offset is worked out exactly every updateInterval (8) samples (kept by
    multiplying it by exp (-updateInterval / (tau x rate)) at each point, then one exp2() for
    the ratio there), and in between it runs in a straight line in semitones: the ratio is
    multiplied by the same factor every sample, one multiply, as the filter's coefficients are
    updated every 16 samples rather than every sample. The offset's curve is convex, so the
    straight line strays from it by at most (AMOUNT +-48, the worst case): 0.1 cent at DECAY
    100 ms and 9 cents at 10 ms (44.1 kHz; 0.5 cent at 192 kHz), only in the first stretches
    of the drop. At DECAY 1 ms the drop is 60 dB down after 44 samples at 44.1 kHz, a click of pitch
    rather than a sweep, and only the points are exact.

    The envelope ends when the offset falls under endSemitones (a hundredth of a cent): the
    last stretch runs to a ratio of exactly 1, and from then on isActive() is false and the
    voice no longer reads it. With AMOUNT 0 the envelope never starts, so the voice runs
    v1.14's code, operation for operation.

    AMOUNT and DECAY are read when a note starts and hold for that note, so turning either
    knob never moves a sounding note's pitch in a step. Nothing here allocates.
*/
struct PitchEnvelopeSettings
{
    float amountSemitones = 0.0f;   // PITCH AMOUNT, -48..48: 0 skips it
    float decaySeconds    = 0.1f;   // PITCH DECAY, 0.001..5 s

    static constexpr float maxAmountSemitones = 48.0f;
    static constexpr float minDecaySeconds = 0.001f, maxDecaySeconds = 5.0f;
};

class PitchEnvelope
{
public:
    /** The ratio is worked out exactly this often (samples) and interpolated in between. */
    static constexpr int updateInterval = 8;

    /** The offset has fallen this far (60 dB) when DECAY has passed: tau = DECAY / ln (decayRange). */
    static constexpr double decayRange = 1000.0;

    /** Under this offset (a hundredth of a cent) the envelope ends, at a ratio of exactly 1. */
    static constexpr float endSemitones = 1.0e-4f;

    /** The model: the offset in semitones `seconds` after the note started. */
    static double offsetAt (const PitchEnvelopeSettings& s, double seconds) noexcept
    {
        const auto c = clamped (s);
        return (double) c.amountSemitones * std::exp (-seconds * std::log (decayRange) / (double) c.decaySeconds);
    }

    /** The settings as the envelope uses them: AMOUNT within +-48, DECAY within 1 ms .. 5 s. */
    static PitchEnvelopeSettings clamped (const PitchEnvelopeSettings& s) noexcept
    {
        PitchEnvelopeSettings c = s;
        c.amountSemitones = std::clamp (s.amountSemitones, -PitchEnvelopeSettings::maxAmountSemitones,
                                        PitchEnvelopeSettings::maxAmountSemitones);
        c.decaySeconds = std::clamp (s.decaySeconds, PitchEnvelopeSettings::minDecaySeconds,
                                     PitchEnvelopeSettings::maxDecaySeconds);
        return c;
    }

    /** The session's rate; ends any envelope running. */
    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate > 0.0 ? newSampleRate : sampleRate;
        reset();
    }

    /** A new note: the offset starts at AMOUNT (AMOUNT 0: nothing starts, and any envelope still running ends). */
    void start (const PitchEnvelopeSettings& settings) noexcept
    {
        const auto s = clamped (settings);
        if (s.amountSemitones == 0.0f)
        {
            reset();
            return;
        }
        // @code pitchEnvAmount=s.amountSemitones pitchEnvDecay=s.decaySeconds
        decayPerUpdate = std::exp (-(double) updateInterval * std::log (decayRange) / ((double) s.decaySeconds * sampleRate));
        pointSemitones = s.amountSemitones;
        current = std::exp2 (s.amountSemitones / 12.0f);
        // @end
        active = true;
        beginStretch();
    }

    /** Ends it at once (the voice went silent, or the sample rate changed). */
    void reset() noexcept
    {
        active = false;
        current = toRatio = 1.0f;
        stepFactor = 1.0f;
        pointSemitones = 0.0;
        position = 0;
    }

    /** True from a note's start until the offset has run down to 0. */
    bool isActive() const noexcept   { return active; }

    /** This sample's pitch ratio, 2^(offset / 12) (1 when inactive). */
    float ratio() const noexcept   { return current; }

    /** One sample on. */
    void advance() noexcept
    {
        if (! active)
            return;
        if (++position < updateInterval)
        {
            current *= stepFactor;   // a straight line in semitones
            return;
        }
        current = toRatio;
        if (pointSemitones == 0.0)   // the last stretch has reached 1
        {
            reset();
            return;
        }
        beginStretch();
    }

    /** The ratio `samples` samples from now (the grain cloud renders ahead of the voice's loop):
        the same points and lines in semitones advance() will give, to within float rounding. */
    float ratioAhead (int samples) const noexcept
    {
        if (! active || samples <= 0)
            return current;
        const int ahead = position + samples;
        const int stretches = ahead / updateInterval, within = ahead % updateInterval;
        if (stretches == 0)
            return current * std::pow (stepFactor, (float) samples);
        if (pointSemitones == 0.0)
            return 1.0f;   // past the last stretch
        const auto from = (float) (pointSemitones * std::pow (decayPerUpdate, (double) (stretches - 1)));
        if (std::abs (from) < endSemitones)
            return 1.0f;
        const auto to = (float) ((double) from * decayPerUpdate);
        const float end = std::abs (to) < endSemitones ? 0.0f : to;
        return std::exp2 ((from + (end - from) * (float) within / (float) updateInterval) / 12.0f);
    }

private:
    /** From the point just reached to the next one, updateInterval samples on. */
    void beginStretch() noexcept
    {
        const double fromSemitones = pointSemitones;
        pointSemitones *= decayPerUpdate;
        if (std::abs (pointSemitones) < (double) endSemitones)
        {
            pointSemitones = 0.0;   // the last stretch: it ends on exactly 1
            toRatio = 1.0f;
        }
        else
        {
            toRatio = std::exp2 ((float) pointSemitones / 12.0f);
        }
        stepFactor = std::exp2 ((float) (pointSemitones - fromSemitones) / (12.0f * (float) updateInterval));
        position = 0;
    }

    double sampleRate = 44100.0;
    bool  active = false;
    double decayPerUpdate = 1.0;            // exp (-updateInterval / (tau x rate))
    double pointSemitones = 0.0;            // the offset at the end of this stretch (0: the last one); in double,
                                            // so 45 000 multiplies (DECAY 5 s at 192 kHz) don't drift
    float current = 1.0f;                   // this sample's ratio
    float toRatio = 1.0f;                   // the ratio at the end of this stretch
    float stepFactor = 1.0f;                // this stretch's ratio from one sample to the next
    int   position = 0;                     // samples into this stretch, 0 .. updateInterval - 1
};
