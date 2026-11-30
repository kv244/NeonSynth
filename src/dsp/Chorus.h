// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <juce_audio_basics/juce_audio_basics.h>

/**
    @file Chorus.h

    v1.15.0 "Space": the chorus, the first of the effects on the summed voices (chorus -> echo,
    after CHARACTER and the LFO's tremolo, before GAIN and the soft clipper).

    Two delayed copies, 5-25 ms, swept by quadrature LFOs (90 degrees apart, so left and right
    move in opposite directions), read with Hermite interpolation. MIX 0 skips the stage: the
    processor does not call process() while isActive() is false, so the output is v1.14's
    sample for sample.

    (P0 interface; agent E fills in the DSP.)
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

    void prepare (double newSampleRate) noexcept   { sampleRate = newSampleRate; reset(); }
    void reset() noexcept                          {}
    void setSettings (const ChorusSettings& s) noexcept   { settings = s; }

    /** False at MIX 0 (once any fade to 0 has ended): the stage is skipped. */
    bool isActive() const noexcept   { return settings.mix > 0.0f; }

    /** In place, on the stereo pair. Audio thread; allocates nothing. */
    void process (float* left, float* right, int numSamples) noexcept
    {
        juce::ignoreUnused (left, right, numSamples);
    }

private:
    double sampleRate = 44100.0;
    ChorusSettings settings;
};
