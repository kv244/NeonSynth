// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include "dsp/Lfo.h"
#include <array>
#include <cmath>
#include <limits>

/**
    @file GrainMovement.h

    v1.16.5 "Movement": the small pieces of the grain cloud's new controls that the
    engine and the editor share (GrainCloud.h renders them, GrainPage and GrainView draw them).

      - SCAN SYNC (D6): SCAN's size picks one of the LFO's nine divisions (Lfo::Division,
        Lfo::divisionBeats: the LFO's own table, not a copy) as the time the head takes to
        cross the whole sample at the host's tempo; its sign is the direction. The knob's
        range is cut into nine equal bands, slowest (4 bars) at the centre, fastest (1/16T)
        at the ends, so the knob speeds up monotonically: the bands follow the divisions
        sorted by length (1/8T, a third of a beat, is longer than 1/16).
      - PAN SPREAD (D4): each grain's position is the voice's own pan plus its offset,
        held to the edges, through the voice's constant-power law (sqrt2 cos, sqrt2 sin,
        unity at the centre). gainLeft^2 + gainRight^2 = 2 wherever a grain lands, so the
        cloud's power does not depend on PAN SPREAD.
*/
namespace GrainMovement
{
    /** SCAN's range, -2..2 x the file's own speed (the parameter's range). */
    static constexpr float maxScan = 2.0f;

    /** The LFO's divisions, slowest first (the order SCAN's bands take them in). */
    static constexpr std::array<Lfo::Division, 9> divisionsBySpeed {
        Lfo::Division::bars4, Lfo::Division::bars2, Lfo::Division::bar1, Lfo::Division::half, Lfo::Division::quarter,
        Lfo::Division::eighth, Lfo::Division::eighthTriplet, Lfo::Division::sixteenth, Lfo::Division::sixteenthTriplet };

    /** The division SCAN picks with SCAN SYNC on (only meaningful for SCAN != 0). */
    inline Lfo::Division syncDivision (float scan) noexcept
    {
        const float magnitude = std::abs (scan) / maxScan;
        const int band = (int) (magnitude * (float) divisionsBySpeed.size());
        return divisionsBySpeed[(size_t) juce::jlimit (0, (int) divisionsBySpeed.size() - 1, band)];
    }

    /** The division's name as the LFO's Division box shows it ("4 bars" .. "1/16T"). */
    inline const char* divisionName (Lfo::Division d) noexcept
    {
        constexpr const char* names[] = { "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/8T", "1/16T" };
        return names[juce::jlimit (0, 8, (int) d)];
    }

    /** Seconds the synced head takes to cross the whole sample. */
    inline double crossingSeconds (Lfo::Division d, double bpm, double beatsPerBar) noexcept
    {
        const bool sensibleBar = beatsPerBar >= Lfo::minBeatsPerBar && beatsPerBar <= Lfo::maxBeatsPerBar;
        const double beats = Lfo::divisionBeats (d, sensibleBar ? beatsPerBar : Lfo::commonTimeBeatsPerBar);
        return beats * 60.0 / juce::jmax (1.0, bpm);
    }

    /** The musical time the cloud follows with SCAN SYNC on, set once per block: the LFO's own
        transport (lfoTransport() in NeonSynthProcessor.cpp), so the head keeps the LFO's tempo (the host's
        when it reports one, playing or not, else the Sequencer Tempo) and its bar lines. */
    using Clock = Lfo::Transport;

    /**
        SCAN SYNC with a host playing: where the head restarts. Restarts fall on each bar line,
        or for the 2- and 4-bar divisions every cycle, counted as the LFO counts its bar divisions
        (Lfo::songPositionInCycles): from beat 0, or after a change of time signature from the
        host's last bar line. Free-running (no host playing) it never restarts.
    */
    struct BarRestarts
    {
        static constexpr juce::int64 none = std::numeric_limits<juce::int64>::min();
        static constexpr double tolerance = 1.0e-9;   // a bar line a rounding error away counts as here
        juce::int64 index = none;                     // the bar (or cycle) the head is in

        /** For a render() call of numSamples starting `blockSample` into the clock's block: the sample
            (1..numSamples-1) of the next restart, or -1; `now` is set if one falls on its first sample. */
        int next (const Clock& clock, float scan, int blockSample, double hostRate, int numSamples, bool& now) noexcept
        {
            now = false;
            if (! clock.hostPlaying || scan == 0.0f || ! std::isfinite (clock.ppq))
            {
                index = none;
                return -1;
            }

            const bool sensibleBar = clock.beatsPerBar >= Lfo::minBeatsPerBar && clock.beatsPerBar <= Lfo::maxBeatsPerBar;
            const double bar = sensibleBar ? clock.beatsPerBar : Lfo::commonTimeBeatsPerBar;
            const double cycleBeats = juce::jmax (bar, Lfo::divisionBeats (syncDivision (scan), bar));
            const double beatsPerSample = juce::jmax (1.0, clock.bpm) / 60.0 / hostRate;
            Clock position = clock;   // at this call's first sample
            position.ppq += (double) blockSample * beatsPerSample;
            const double cycles = Lfo::songPositionInCycles (position, cycleBeats, bar, true);
            const auto here = (juce::int64) std::floor (cycles + tolerance);

            if (index == none || here < index || here > index + 1)
                index = here;   // the first block, or the host jumped: count from here
            else if (here == index + 1)
            {
                now = true;
                index = here;
            }

            const int at = (int) std::ceil (((double) (here + 1) - cycles) * cycleBeats / beatsPerSample - tolerance);
            return at > 0 && at < numSamples ? at : -1;
        }

        /** The restart next() pointed at has been made. */
        void passed() noexcept   { ++index; }
    };

    /** Left and right gains of the voice's constant-power pan law at p (-1..1); centre = 1, 1. */
    struct PanGains { float left = 1.0f, right = 1.0f; };

    inline PanGains panGains (float p) noexcept
    {
        const float angle = (juce::jlimit (-1.0f, 1.0f, p) + 1.0f) * juce::MathConstants<float>::pi * 0.25f;   // 0 .. pi/2
        return { juce::MathConstants<float>::sqrt2 * std::cos (angle), juce::MathConstants<float>::sqrt2 * std::sin (angle) };
    }
}
