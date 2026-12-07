// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>

/**
    @file FeedbackLfoTag.h

    v1.16.5 LFO FEEDBACK's view on the FEEDBACK page (layout spec section 3): a small tag in the
    empty corner above the loop picture's tap, with a sine glyph and a dot riding the LFO's present
    value, the amount right-aligned ("+40%"), and a thin line down to the route lines. Hidden at 0%.

    The FeedbackPage paints it over its children (it reaches past LoopView's right edge) and
    repaints only its rectangle, only when what it shows has changed.
*/
struct FeedbackLfoTag
{
    /** Where it goes, on the design grid: the tag, and the line from its foot down to the routes. */
    static inline const juce::Rectangle<int> tagArea { 894, 402, 86, 22 };
    static constexpr int lineX = 898, lineBottom = 433;

    /** Everything it draws, on the design grid (the area to repaint). */
    static juce::Rectangle<int> bounds() noexcept   { return tagArea.withBottom (lineBottom + 1); }

    struct State
    {
        int   amount = 0;          ///< LFO FEEDBACK, whole percent; 0 = hidden
        float phase = 0.0f;        ///< the LFO's phase, 0..1, where the dot is along the glyph
        float value = 0.0f;        ///< the LFO's value, -1..1, the dot's height
        bool operator!= (const State& o) const noexcept
        {
            return amount != o.amount || std::abs (phase - o.phase) > 0.004f || std::abs (value - o.value) > 0.01f;
        }
    };

    /** Paints the tag with `origin` = where the design grid's (0, 0) is in `g`'s coordinates. */
    static void paint (juce::Graphics& g, juce::Point<int> origin, const State& state);

    /** "+40%", "-25%", "0%". */
    static juce::String amountText (int percent);
};
