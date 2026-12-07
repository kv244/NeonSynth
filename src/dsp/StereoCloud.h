// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include "dsp/CytomicSvf.h"
#include "dsp/GrainMovement.h"
#include <vector>

/**
    @file StereoCloud.h

    v1.16.5 PAN SPREAD: the voice's stereo path for the grain cloud.

    With PAN SPREAD each grain has its own place, so the cloud is two channels before the
    voice's filter. GrainCloud renders it as mid (L + R) / 2, which takes the voice's mono path
    exactly as the mono cloud does (envelope, drive, filter, feedback tap, AT -> AMP), and side
    (L - R) / 2, which this class carries through the same gain, ring, filter settings and
    filter mix with a filter state of its own. The voice then writes L = mid + side and
    R = mid - side; the grains already carry the voice's pan, so it is not applied again.
    What the voice adds to the mid that is not the cloud (the -> DELAY comb's return, a Sample
    note fading out) sits in the centre while this path runs.

    The voice switches it on (begin()) for the first block in which the cloud needs it
    (PAN SPREAD above 0, or a grain started with it still sounds) and keeps it until the voice
    goes silent (end()); with PAN SPREAD at 0 it never runs, and the voice is v1.16.2's.
    Switching on splits the filter's state between mid and side in the shares the grains
    sounding then have (all at the voice's pan), so the sound carries on without a step.

    Real-time safe: the side buffer is sized in prepare(), never on the audio thread.
*/
class StereoCloud
{
public:
    void prepare (double sampleRate, int maxBlockSize)
    {
        filter.prepare (sampleRate);
        side.assign ((size_t) juce::jmax (1, maxBlockSize), 0.0f);
        on = false;
    }

    bool isOn() const noexcept   { return on; }

    /** Size of the side buffer: the cloud renders at most this many samples per call. */
    int capacity() const noexcept   { return (int) side.size(); }
    float* sideBuffer() noexcept    { return side.data(); }

    /** Switches on, with the voice's filter (`mid`) split into mid and side at the voice's pan p. */
    void begin (CytomicSvf& mid, float p) noexcept
    {
        const auto gains = GrainMovement::panGains (p);
        filter.copyCoefficientsFrom (mid);
        filter.scaleStateFrom (mid, 0.5f * (gains.left - gains.right));
        mid.scaleStateFrom (mid, 0.5f * (gains.left + gains.right));
        on = true;
    }

    void end() noexcept
    {
        on = false;
        filter.reset();
    }

    /** The voice's filter settings for one side sample (the mid's are set by the voice). */
    struct FilterSettings
    {
        const CytomicSvf& coefficients;
        float drive;                          // the voice's coefficientDrive
        const CytomicSvf::Drive& driveSettings;
        float resonance;                      // the voice's coefficientResonance
        CytomicSvf::Mode mode, previousMode;
        bool  fading;                         // the mode change's crossfade runs
        float fade;                           // ... at this value
    };

    /**
        One side sample: `dry` (the side, already through the envelope and ring) through the
        drive and filter as the voice's filterStep() does, then the filter mix.
    */
    float process (float dry, float ceiling, float mix, const FilterSettings& f) noexcept
    {
        filter.copyCoefficientsFrom (f.coefficients);   // they move every 16 samples while the cutoff glides
        float x = dry;
        if (f.drive > 0.0f)
            x = filter.drive (dry, ceiling, f.driveSettings);
        else
            filter.trackInput (dry);

        const auto o = f.resonance > 0.0f ? filter.processNonlinear (x, ceiling) : filter.processLinear (x);
        float wet = CytomicSvf::select (o, f.mode);
        if (f.fading)
            wet = CytomicSvf::select (o, f.previousMode) + f.fade * (wet - CytomicSvf::select (o, f.previousMode));
        return dry + mix * (wet - dry);
    }

private:
    CytomicSvf filter;          // the side channel's state; the voice's coefficients
    std::vector<float> side;    // the cloud's side channel for this block
    bool on = false;
};
