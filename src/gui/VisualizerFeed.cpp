// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/VisualizerFeed.h"
#include "gui/SlowScopeModel.h"

VisualizerInput VisualizerFeed::fromHeard (const HeardCycle::Frame* frame, int noteStarts)
{
    static_assert (HeardCycle::numBins == points);
    if (frame != nullptr && SlowScopeModel::filledValues (*frame, target))
        ticksWithout = 0;
    else if (++ticksWithout > patience)
        for (auto& v : target)
            v *= fade;
    return finish (noteStarts);
}

VisualizerInput VisualizerFeed::fromOutput (const SignalHistory& history, double sampleRate, float lowestHz, int noteStarts)
{
    // The newest whole period that starts at a rising zero crossing, looking back over one more.
    const bool locked = lowestHz > 0.0f && sampleRate > 0.0;
    constexpr int longest = SignalHistory::size / 2 - 4;
    const double period = juce::jlimit (4.0, (double) longest, locked ? sampleRate / (double) lowestHz : (double) (freeRun * displayRateFactor (sampleRate)));
    const int length = 2 * (int) std::ceil (period) + 4;
    history.copyLatest (recent.data(), length);

    const int latest = length - (int) std::ceil (period) - 2, earliest = juce::jmax (1, latest - (int) std::ceil (period) - 1);
    double start = latest;
    for (int i = latest; i >= earliest; --i)
    {
        const float before = recent[(size_t) i - 1], here = recent[(size_t) i];
        if (before < 0.0f && here >= 0.0f)
        {
            start = i - (double) (here / (here - before));   // between the samples, so a steady wave stands still
            break;
        }
    }
    for (int k = 0; k < points; ++k)
    {
        const double at = start + period * k / points;
        const auto i = (size_t) at;
        const float a = recent[i], b = recent[i + 1], v = a + (b - a) * (float) (at - (double) i);
        target[(size_t) k] = v;
    }
    return finish (noteStarts);
}

VisualizerInput VisualizerFeed::finish (int noteStarts)
{
    // Round off detail narrower than the picture can show: a spike one point wide only flickers.
    auto smooth = target;
    for (auto& v : smooth)
        if (! std::isfinite (v))   // it would stay in `shown` for good
            v = 0.0f;
    for (int pass = 0; pass < smoothing; ++pass)
    {
        const auto from = smooth;
        for (size_t k = 0; k < from.size(); ++k)   // a cycle: the last point is next to the first
            smooth[k] = 0.25f * from[(k + from.size() - 1) % from.size()] + 0.5f * from[k] + 0.25f * from[(k + 1) % from.size()];
    }

    float peak = 0.0f;
    for (const float v : smooth)
        peak = juce::jmax (peak, std::abs (v));
    range = juce::jmax (peak, range * release, quietest);

    // Motion safety (WCAG 2.3.1): a wave that keeps jumping, every tick or at every note of a fast
    // sequence, would make the lines flash. Follow quickly while the changes are few, and more
    // slowly the more there have been in the last second.
    float change = 0.0f;
    for (size_t k = 0; k < smooth.size(); ++k)
        change += std::abs (smooth[k] / range - shown[k]);
    agitation += agitationRate * (change / (float) smooth.size() - agitation);
    const float follow = juce::jmin (quickest, calm / juce::jmax (agitation, 1.0e-6f));

    VisualizerInput input;
    input.noteStarts = noteStarts;
    for (size_t k = 0; k < smooth.size(); ++k)
    {
        shown[k] += follow * (smooth[k] / range - shown[k]);
        input.cycle[k] = shown[k];
    }
    return input;
}

int VisualizerFeed::countNoteStarts (std::span<const float> ages)
{
    int starts = 0;
    for (size_t i = 0; i < juce::jmin (ages.size(), lastAges.size()); ++i)
    {
        // A voice that wasn't sounding, or whose age went back: it began a new note.
        if (ages[i] >= 0.0f && (lastAges[i] < 0.0f || ages[i] < lastAges[i]))
            ++starts;
        lastAges[i] = ages[i];
    }
    return starts;
}
