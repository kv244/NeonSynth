// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <array>
#include <span>
#include "gui/SignalHistory.h"
#include "gui/VisualizerScene.h"
#include "plugin/HeardCycle.h"

/**
    Turns what the editor's timer already read into the visualizer's input (v1.18.4), one cycle of
    the wave a tick. It reads nothing itself: the HEARD tap and the scope's FIFO each have one
    reader, the editor, and a second one would steal frames from SHAPE and SCOPE.

      Oscillator, Random   the HEARD cycle, as the SHAPE strip shows it: the lowest voice, before
                           CHARACTER, the effects and GAIN
      Sample, Granular     one period of the lowest note out of the scope's history, started at a
                           rising zero crossing as SCOPE does; with no note, a fixed 21 ms

    The wave is drawn at the scale of the loudest cycle of the last while, so quiet notes stay
    lower than loud ones but a quiet patch still fills the picture. Each tick moves only part of
    the way to the new cycle, and less while the wave keeps jumping, so that harsh sounds and fast
    sequences stay under WCAG 2.3.1's flash limit (VisualizerTests measures it). Message thread only.
*/
class VisualizerFeed
{
public:
    static constexpr int points = VisualizerInput::points;

    /** Next tick, from HEARD: `frame` is nullptr when no new cycle came. */
    VisualizerInput fromHeard (const HeardCycle::Frame* frame, int noteStarts);

    /** Next tick, from the output. `lowestHz` is 0 with no note sounding. */
    VisualizerInput fromOutput (const SignalHistory& history, double sampleRate, float lowestHz, int noteStarts);

    /** How many notes began since the last call: each voice's age (seconds), or below 0 while it is silent. */
    int countNoteStarts (std::span<const float> ages);

private:
    VisualizerInput finish (int noteStarts);

    static constexpr int   patience = 3;          // ticks a low note may take to complete a cycle (10 Hz)
    static constexpr float fade = 0.75f;          // per tick, once the sound has gone
    static constexpr float quickest = 0.6f;       // how far each tick moves to the new cycle, at most
    static constexpr float calm = 0.014f;         // the mean change a tick may make while the wave keeps jumping
    static constexpr float agitationRate = 0.05f; // per tick: remembers about the last second
    static constexpr int smoothing = 4;           // passes of a 1-2-1 average, about three points wide
    static constexpr float release = 0.998f;      // per tick: the scale halves in about 12 s
    static constexpr float quietest = 0.05f;      // sounds below this stay small
    static constexpr int   freeRun = 1024;        // samples at 48 kHz

    VisualizerInput::Cycle target {}, shown {};
    float range = quietest, agitation = 0.0f;
    int ticksWithout = 0;
    std::array<float, SignalHistory::size> recent {};
    std::array<float, 32> lastAges = [] { std::array<float, 32> a {}; a.fill (-1.0f); return a; }();
};
