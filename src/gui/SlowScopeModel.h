// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include "plugin/HeardCycle.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

/**
    v1.18.2 SLOW (layout-spec.md part 2): what the slow-motion scope shows, without any drawing, so
    the tests can drive it with their own clock.

    The heard cycles (HeardCycle frames) arrive with push(). Running, every 1 / rate seconds a sweep
    starts: the newest frame is latched as the cycle drawn, and the one it replaces becomes "before"
    (the faint ghost). The beam crosses the cycle once per sweep (beamPosition() 0..1, from the clock
    given to advance()). Paused, the beam parks at the right end and frames that arrive change
    nothing, until step(): the next frame pushed after it is latched and the shown one becomes
    "before". PIN keeps the shown cycle as a reference until it is released; while pinned the ghost
    is the pinned cycle, not "before" (one ghost at a time). STEP walks the cycles as they reach the
    editor, not every consecutive one (that "tape" was left out of the design).

    Times are milliseconds on any steady clock (juce::Time::getMillisecondCounterHiRes()). Message thread.
*/
class SlowScopeModel
{
public:
    using Frame = HeardCycle::Frame;
    static constexpr int minRate = 1, maxRate = 20, defaultRate = 4;
    static constexpr double noNoteMs = 500.0;   // no frame for this long: no note (the faint state)

    void setRate (int hz) noexcept   { rateHz = std::clamp (hz, minRate, maxRate); }
    int getRate() const noexcept     { return rateHz; }
    double sweepMs() const noexcept  { return 1000.0 / (double) rateHz; }

    /** Paused, the beam parks and the cycle stays; running again, a sweep starts at nowMs. */
    void setPaused (bool shouldPause, double nowMs) noexcept
    {
        if (paused == shouldPause)
            return;
        paused = shouldPause;
        stepPending = false;
        sweepStartMs = nowMs;
    }
    bool isPaused() const noexcept   { return paused; }

    /** Paused only: the next frame pushed is latched. Returns false (and does nothing) while running. */
    bool step() noexcept
    {
        if (! paused)
            return false;
        stepPending = true;
        return true;
    }
    bool isStepPending() const noexcept   { return stepPending; }

    /** Pinned, the shown cycle is kept as the reference (or the next one, if none is shown yet). */
    void setPinned (bool shouldPin) noexcept
    {
        pinned = shouldPin;
        hasPinnedFrame = shouldPin && hasCurrent;
        if (hasPinnedFrame)
            pinnedFrame = currentFrame;
    }
    bool isPinned() const noexcept   { return pinned; }

    /** A cycle the editor read from the tap. */
    void push (const Frame& frame, double nowMs) noexcept
    {
        latestFrame = frame;
        hasLatest = true;
        lastFrameMs = nowMs;
        if (! hasCurrent)
        {
            latch (frame, false);   // the first cycle shows at once, running or paused
            sweepStartMs = nowMs;
        }
        else if (paused && stepPending)
        {
            latch (frame, true);
            stepPending = false;
        }
    }

    /** Moves the clock on: starts a sweep when one is due. Returns true if the drawing changed (the
        beam moved or a new cycle was latched). */
    bool advance (double nowMs) noexcept
    {
        bool changed = false;
        if (! paused && hasCurrent && nowMs - sweepStartMs >= sweepMs())
        {
            latch (latestFrame, true);
            sweepStartMs += sweepMs();
            if (nowMs - sweepStartMs >= sweepMs())
                sweepStartMs = nowMs;   // far behind (a stalled timer): start afresh rather than catch up
            changed = true;
        }
        const float beam = paused || ! hasCurrent ? 1.0f
                         : (float) std::clamp ((nowMs - sweepStartMs) / sweepMs(), 0.0, 1.0);
        if (beam != beamAt)
        {
            beamAt = beam;
            changed = true;
        }
        return changed;
    }

    /** Where the beam is along the cycle: 0 at the left, 1 at the right (parked while paused). */
    float beamPosition() const noexcept   { return beamAt; }

    /** A cycle has arrived within noNoteMs. */
    bool hasNote (double nowMs) const noexcept   { return hasLatest && nowMs - lastFrameMs < noNoteMs; }

    const Frame* current() const noexcept   { return hasCurrent ? &currentFrame : nullptr; }
    const Frame* before() const noexcept    { return hasBefore ? &beforeFrame : nullptr; }
    const Frame* pinnedCycle() const noexcept   { return hasPinnedFrame ? &pinnedFrame : nullptr; }

    /** The ghost drawn under the cycle: the pinned reference while PIN is on, else "before". */
    const Frame* ghost() const noexcept   { return pinned ? pinnedCycle() : before(); }

    /** Sweeps (and STEPs) latched so far: counts the new cycles drawn. */
    int getLatchCount() const noexcept   { return latches; }

    /** SLOW turned off: forget the cycles (a fresh view runs; the rate stays). */
    void reset() noexcept
    {
        hasCurrent = hasBefore = hasLatest = hasPinnedFrame = false;
        paused = pinned = stepPending = false;
        beamAt = 1.0f;
        latches = 0;
    }

    /** The frame's values with the empty (NaN) bins filled from their filled neighbours, round the
        cycle, as the SHAPE strip draws HEARD. False if every bin is empty. */
    static bool filledValues (const Frame& frame, std::array<float, HeardCycle::numBins>& v) noexcept
    {
        constexpr int n = HeardCycle::numBins;
        v = frame.values;
        int firstFilled = -1;
        for (int k = 0; k < n && firstFilled < 0; ++k)
            if (std::isfinite (v[(size_t) k]))
                firstFilled = k;
        if (firstFilled < 0)
            return false;
        for (int k = firstFilled; k < firstFilled + n; )
        {
            int next = k + 1;
            while (next < firstFilled + n && ! std::isfinite (v[(size_t) (next % n)]))
                ++next;
            const float a = v[(size_t) (k % n)], b = v[(size_t) (next % n)];
            for (int j = k + 1; j < next; ++j)
                v[(size_t) (j % n)] = a + (b - a) * (float) (j - k) / (float) (next - k);
            k = next;
        }
        return true;
    }

    /** The largest magnitude among a frame's filled bins (0 for none). */
    static float peakOf (const Frame& frame) noexcept
    {
        float peak = 0.0f;
        for (float x : frame.values)
            if (std::isfinite (x))
                peak = std::max (peak, std::abs (x));
        return peak;
    }

private:
    void latch (const Frame& frame, bool keepBefore) noexcept
    {
        if (keepBefore && hasCurrent)
        {
            beforeFrame = currentFrame;
            hasBefore = true;
        }
        currentFrame = frame;
        hasCurrent = true;
        if (pinned && ! hasPinnedFrame)
        {
            pinnedFrame = frame;
            hasPinnedFrame = true;
        }
        ++latches;
    }

    Frame currentFrame, beforeFrame, pinnedFrame, latestFrame;
    bool hasCurrent = false, hasBefore = false, hasPinnedFrame = false, hasLatest = false;
    bool paused = false, pinned = false, stepPending = false;
    int rateHz = defaultRate;
    int latches = 0;
    double sweepStartMs = 0.0, lastFrameMs = -1.0e9;
    float beamAt = 1.0f;
};
