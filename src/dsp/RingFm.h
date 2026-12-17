// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

/**
    @file RingFm.h

    The ring modulator and FM of v1.13.0: one sine carrier per voice serves both.

    - Ring modulation multiplies the voice's signal by the carrier:
          y = (1 - MIX) x + MIX x c
      so each partial at f splits into f + fc and |f - fc|. It sits after FOLD (and after the
      Sample and Granular sources, which have no FOLD), before the amp envelope and the filter.
      Products above Nyquist alias; nothing here removes them.
    - FM is phase modulation, the form Yamaha's FM synths use: the oscillator reads its wave at
          phase t + INDEX c / 2 pi
      (in cycles), so INDEX is the peak phase deviation in radians. The voice hands that offset
      to the oscillators through PhaseModulation (Oscillator.h); v1.14's feedback stage adds its
      own offset to the same input.

    The carrier is never heard on its own (the voice still has one oscillator). Its frequency is
    RATIO x the note's pitch, following glide, bend, vibrato and the LFO exactly as the sources
    do (TRACK on), or a fixed HZ (TRACK off).

    The carrier is a quadrature oscillator: a unit phasor (cos, sin) rotated by the phase step
    each sample, four multiplies and two adds in double precision. It is renormalised once per
    block (one Newton step towards length 1), which holds its level to within 1e-12 however
    long it runs. While the pitch moves, the rotation follows the per-sample step: small changes
    rotate the rotation itself by a Taylor series accurate to about 1e-15; a larger jump (a new
    block, a bend arriving) computes it afresh with cos and sin.

    MIX and INDEX glide over 10 ms, so turning either never clicks; with both at 0 and not
    gliding, isActive() is false and the voice runs v1.12's code, operation for operation.

    Audio thread only; no allocation.
*/
struct RingFmSettings
{
    // The parameters' ranges and defaults (v1.13.0 plan).
    static constexpr float minRatio = 0.5f, maxRatio = 8.0f, defaultRatio = 1.0f;
    static constexpr float minHz = 1.0f, maxHz = 5000.0f, defaultHz = 440.0f;
    static constexpr float maxIndex = 10.0f;   ///< radians of peak phase deviation

    float ratio = defaultRatio;   ///< carrier = ratio x the note's pitch, with TRACK on
    float hz    = defaultHz;      ///< carrier frequency with TRACK off
    bool  track = true;           ///< TRACK: follow the note's pitch
    float mix   = 0.0f;           ///< 0..1, ring modulation's dry/wet; 0 skips it
    float index = 0.0f;           ///< 0..10, FM's peak deviation in radians; 0 skips it
};

class RingFmCarrier
{
public:
    /** MIX and INDEX glide this long (10 ms, as Sculpt's knobs), so neither clicks when turned. */
    static constexpr double smoothingSeconds = 0.01;

    /** The carrier's step is capped here (cycles per sample), as the oscillators' is: under Nyquist. */
    static constexpr double maxStep = 0.49;

    /** Below this change in the rotation (radians), it is turned by a Taylor series rather than set with cos and sin. */
    static constexpr double smallTurnChange = 0.01;

    void prepare (double newSampleRate) noexcept
    {
        sampleRate = newSampleRate;
        mix.reset (newSampleRate, smoothingSeconds);
        index.reset (newSampleRate, smoothingSeconds);
        mix.setCurrentAndTargetValue (settings.mix);
        index.setCurrentAndTargetValue (settings.index);
        resetPhase();
    }

    /** Once per block. MIX and INDEX glide to the new values; RATIO, HZ and TRACK apply at the next beginBlock(). */
    void set (const RingFmSettings& s) noexcept
    {
        settings.ratio = juce::jlimit (RingFmSettings::minRatio, RingFmSettings::maxRatio, s.ratio);
        settings.hz    = juce::jlimit (RingFmSettings::minHz, RingFmSettings::maxHz, s.hz);
        settings.track = s.track;
        settings.mix   = juce::jlimit (0.0f, 1.0f, s.mix);
        settings.index = juce::jlimit (0.0f, RingFmSettings::maxIndex, s.index);
        mix.setTargetValue (settings.mix);
        index.setTargetValue (settings.index);
    }

    /** A silent voice starts a note: MIX and INDEX jump to their settings (as the voice's other controls do). */
    void snapToSettings() noexcept
    {
        mix.setCurrentAndTargetValue (settings.mix);
        index.setCurrentAndTargetValue (settings.index);
    }

    /** Back to phase 0 (prepare, and the processor's reset, so a render can be repeated exactly). */
    void resetPhase() noexcept
    {
        re = 1.0;
        im = 0.0;
    }

    /** True while either stage is on or gliding; false means the voice skips all of this. */
    bool isActive() const noexcept   { return ringActive() || fmActive(); }
    bool ringActive() const noexcept { return mix.isSmoothing() || mix.getTargetValue() > 0.0f; }
    bool fmActive() const noexcept   { return index.isSmoothing() || index.getTargetValue() > 0.0f; }

    /** TRACK: the carrier follows the voice's pitch ratio (next (ratio)); off, it ignores it. */
    bool tracksPitch() const noexcept   { return settings.track; }

    /**
        Once per block while active: renormalises the phasor and sets the step for this block.
        noteStep is the note's own frequency over the sample rate (before any pitch ratio).
    */
    void beginBlock (double noteStep) noexcept
    {
        const double lengthCorrection = 1.5 - 0.5 * (re * re + im * im);   // one Newton step towards 1 / |phasor|
        re *= lengthCorrection;
        im *= lengthCorrection;

        // @code ringTrack=settings.track:bool ringRatio=settings.ratio ringHz=settings.hz
        const double step = settings.track ? (double) settings.ratio * noteStep : (double) settings.hz / sampleRate;
        baseTurn = juce::MathConstants<double>::twoPi * juce::jlimit (0.0, maxStep, step);
        // @end
        setTurn (baseTurn);
    }

    /** One carrier sample, -1..1, at this block's fixed step (TRACK off, or no pitch movement). */
    float next() noexcept
    {
        rotate();
        return (float) im;
    }

    /** One carrier sample with the pitch multiplied by pitchRatio (TRACK on, the pitch moving). */
    float next (float pitchRatio) noexcept
    {
        const double turn = juce::jmin (baseTurn * (double) pitchRatio, juce::MathConstants<double>::twoPi * maxStep);
        if (turn != rotationTurn)
            followTurn (turn);
        rotate();
        return (float) im;
    }

    /** The carrier's frequency now, in cycles per sample. */
    float getStep() const noexcept   { return (float) (rotationTurn * (1.0 / juce::MathConstants<double>::twoPi)); }

    /** Ring modulation of x by the carrier sample c, with MIX advanced one sample. Call only while ringActive(). */
    float ring (float x, float c) noexcept
    {
        // @code ringMix=mix.getNextValue()
        const float m = mix.getNextValue();
        lastRingFactor = 1.0f + m * (c - 1.0f);
        return x * lastRingFactor;   // (1 - m) x + m x c, with one multiply on x
        // @end
    }

    /** What the last ring() multiplied by; 1 after clearRingFactor() (v1.16.5: the stereo
        cloud's side channel takes the same ring as the mid). */
    float ringFactor() const noexcept    { return lastRingFactor; }
    void clearRingFactor() noexcept      { lastRingFactor = 1.0f; }

    /** INDEX, advanced one sample. Call once per sample while fmActive(). */
    float nextIndex() noexcept   { return index.getNextValue(); }

    /** The phase offset, in cycles, for carrier sample c at INDEX `indexNow`: INDEX c / 2 pi. */
    static float phaseOffset (float c, float indexNow) noexcept
    {
        // @code fmIndex=indexNow
        return indexNow * c * (1.0f / juce::MathConstants<float>::twoPi);
        // @end
    }

    /**
        How far that offset can move in one sample, in cycles: INDEX times the carrier's step
        (the sine's slope is at most its step in radians, over 2 pi to make cycles). Added to
        the oscillator's own step it bounds the wave's fastest instantaneous frequency, which
        CUSTOM's table choice reads.
    */
    float phaseOffsetSlope (float indexNow) const noexcept   { return indexNow * getStep(); }

    const RingFmSettings& getSettings() const noexcept   { return settings; }

    /** The phasor's length: the carrier's level, 1 when exact (tests). */
    double getLevel() const noexcept   { return std::sqrt (re * re + im * im); }

private:
    void rotate() noexcept
    {
        const double nextRe = re * rotationCos - im * rotationSin;
        im = re * rotationSin + im * rotationCos;
        re = nextRe;
    }

    void setTurn (double turn) noexcept
    {
        rotationTurn = turn;
        rotationCos = std::cos (turn);
        rotationSin = std::sin (turn);
    }

    /** Moves the rotation to `turn` radians per sample: by a small rotation of its own when close. */
    void followTurn (double turn) noexcept
    {
        const double d = turn - rotationTurn;
        if (std::abs (d) >= smallTurnChange)
        {
            setTurn (turn);
            return;
        }
        // cos d and sin d to d^4 and d^5: the error (d^6 / 720) is under 2e-15 for d < 0.01.
        const double d2 = d * d;
        const double c = 1.0 - d2 * (0.5 - d2 * (1.0 / 24.0));
        const double s = d * (1.0 - d2 * ((1.0 / 6.0) - d2 * (1.0 / 120.0)));
        const double nextCos = rotationCos * c - rotationSin * s;
        rotationSin = rotationSin * c + rotationCos * s;
        rotationCos = nextCos;
        rotationTurn = turn;
    }

    RingFmSettings settings;
    juce::SmoothedValue<float> mix { 0.0f }, index { 0.0f };
    float lastRingFactor = 1.0f;   // see ringFactor()
    double sampleRate = 44100.0;
    double re = 1.0, im = 0.0;                    // the phasor: (cos, sin) of the carrier's phase
    double baseTurn = 0.0;                        // this block's step at the note's own pitch, radians
    double rotationTurn = 0.0;                    // the step the rotation is set to, radians
    double rotationCos = 1.0, rotationSin = 0.0;  // the rotation per sample
};
