// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <limits>

/**
    v1.17.3: the SHAPE strip's HEARD trace. One cycle of one voice as it leaves the voice: after
    RING (at its MIX), the amp envelope, DRIVE and the FILTER (at its mix), and AT -> AMP, before the
    pan and before the voices are summed (so before CHARACTER, the tremolo, the effects and GAIN).

    The voice the processor picks (the lowest sounding Oscillator or Random voice) hands each sample
    and the oscillator phase it was read at to write(). The samples are put in 256 bins by that
    phase, so bin k is phase k / 256 of the cycle, the same x as the SHAPE strip's built cycle. When
    the phase wraps the cycle is complete: each bin's mean is published, and a bin no sample fell
    into (a short period, under 256 samples) is NaN, which the view interpolates over.

    Publishing is a triple buffer: the audio thread fills its back slot and swaps it with the middle
    one in a single atomic exchange; the editor swaps the middle one in as its front slot when the
    "new" bit is set. Neither side waits or allocates, and a slow reader only misses frames.

    It only reads the voice's signal: the audio is the same with the tap on or off, sample for
    sample (the compare test checks).
*/
class HeardCycle
{
public:
    static constexpr int numBins = 256;

    /** A published cycle: numBins values at true scale (the built cycle's +-1), NaN where empty. */
    struct Frame
    {
        std::array<float, numBins> values {};
        std::uint32_t serial = 0;   // counts the cycles published
    };

    //==========================================================================
    // Audio thread.

    /** A new voice (or none) is shown: forget the cycle in progress. */
    void restart() noexcept
    {
        inProgress = false;
        lastPhase = 2.0f;
    }

    /**
        Which voice feeds the tap: the processor names the lowest sounding one at each block, or
        -1 for none. With none, the first voice to render an Oscillator or Random sample in the
        block claims it, so a short note that starts and ends inside one host block is shown too.
    */
    void setOwner (int voice) noexcept
    {
        if (voice != owner)
        {
            owner = voice;
            restart();   // a cycle half from one voice and half from another means nothing
        }
    }

    /** Called by a voice before it writes: true if it is the owner (claiming the tap if no one is). */
    bool ownedBy (int voice) noexcept
    {
        if (owner < 0)
            setOwner (voice);
        return owner == voice;
    }

    /**
        One sample `value`, read at oscillator phase `phase` (0..1). A phase lower than the last
        one means the oscillator wrapped: the cycle so far is published (if it began at a wrap) and
        a new one starts with this sample.
    */
    void write (float value, float phase) noexcept
    {
        if (phase < lastPhase)
        {
            if (inProgress)
                publish();
            sums.fill (0.0f);
            counts.fill (0);
            inProgress = lastPhase <= 1.0f;   // the first wrap seen starts the first whole cycle
        }
        lastPhase = phase;

        if (! std::isfinite (value))
            return;
        int bin = (int) (phase * (float) numBins);
        bin = bin < 0 ? 0 : (bin >= numBins ? numBins - 1 : bin);
        sums[(size_t) bin] += value;
        ++counts[(size_t) bin];
    }

    //==========================================================================
    // Message thread.

    /** Copies the newest cycle into `dest` if one arrived since the last call; returns true then. */
    bool read (Frame& dest) noexcept
    {
        if ((shared.load (std::memory_order_relaxed) & newBit) == 0)
            return false;
        front = shared.exchange (front, std::memory_order_acq_rel) & indexMask;
        dest = slots[(size_t) front];
        return true;
    }

private:
    void publish() noexcept
    {
        auto& slot = slots[(size_t) back];
        for (size_t k = 0; k < (size_t) numBins; ++k)
            slot.values[k] = counts[k] > 0 ? sums[k] / (float) counts[k] : std::numeric_limits<float>::quiet_NaN();
        slot.serial = ++serial;
        back = shared.exchange (back | newBit, std::memory_order_acq_rel) & indexMask;
    }

    static constexpr int indexMask = 3, newBit = 4;

    // Audio thread's.
    std::array<float, numBins> sums {};
    std::array<int, numBins> counts {};
    float lastPhase = 2.0f;   // above any phase: the next sample counts as a wrap
    int owner = -1;
    bool inProgress = false;
    std::uint32_t serial = 0;
    int back = 0;

    // Shared: the middle slot's index, and whether it holds a frame the reader hasn't taken.
    std::atomic<int> shared { 1 };
    std::array<Frame, 3> slots {};

    // Message thread's.
    int front = 2;
};
