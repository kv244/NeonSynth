// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/FeedbackLfoTag.h"
#include "gui/NeonStyle.h"
#include "gui/CrtFrame.h"

juce::String FeedbackLfoTag::amountText (int percent)
{
    return (percent > 0 ? "+" : "") + juce::String (percent) + "%";
}

void FeedbackLfoTag::paint (juce::Graphics& g, juce::Point<int> origin, const State& state)
{
    if (state.amount == 0)
        return;   // hidden at 0%

    const auto tag = (tagArea + origin).toFloat();
    constexpr float glyphWidth = 26.0f;

    // The line down to the route lines, then the tag over its top.
    g.setColour (neon::hot.withAlpha (0.5f));
    g.fillRect ((float) (lineX + origin.x), tag.getBottom(), 1.0f, (float) (lineBottom + origin.y) - tag.getBottom());

    g.setColour (neon::displayInset.withAlpha (0.92f));
    g.fillRect (tag);
    g.setColour (neon::hot.withAlpha (0.6f));
    g.drawRect (tag, 1.0f);

    // One cycle of a sine, and a white dot at the LFO's phase and value.
    const auto glyph = tag.reduced (5.0f, 5.0f).withWidth (glyphWidth);
    const float mid = glyph.getCentreY(), swing = glyph.getHeight() * 0.5f;
    juce::Path sine;
    for (int k = 0; k <= 26; ++k)
    {
        const float t = (float) k / 26.0f;
        const juce::Point<float> p { glyph.getX() + t * glyphWidth, mid - swing * std::sin (juce::MathConstants<float>::twoPi * t) };
        if (k == 0) sine.startNewSubPath (p); else sine.lineTo (p);
    }
    g.setColour (neon::hot.withAlpha (0.8f));
    g.strokePath (sine, juce::PathStrokeType (1.2f));
    const juce::Point<float> dot { glyph.getX() + juce::jlimit (0.0f, 1.0f, state.phase) * glyphWidth,
                                   mid - swing * juce::jlimit (-1.0f, 1.0f, state.value) };
    g.setColour (juce::Colours::white);
    g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre (dot));

    g.setColour (neon::crt::frame::lit (neon::hot));
    g.setFont (neon::font (12.0f, true));
    g.drawText (amountText (state.amount), tag.reduced (5.0f, 0.0f), juce::Justification::centredRight, false);
}
