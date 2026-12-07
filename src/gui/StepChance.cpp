// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/StepChance.h"
#include "gui/CrtTheme.h"
#include "sequencer/StepSequencer.h"

namespace StepChance
{
    namespace
    {
        constexpr float lineThickness = 1.2f;
        constexpr float lineAlpha     = 0.9f;
        constexpr float offLineAlpha  = 0.35f;
        constexpr float extraWash     = 0.10f;   // the fill's lift at 80% and below ...
        constexpr float rampPoints    = 20.0f;   // ... ramping in over the first 20 points, so 99% does not jump
        constexpr float tagWidth = 44.0f, tagHeight = 18.0f, tagGap = 4.0f, tagFontHeight = 13.0f;

        void paintLine (juce::Graphics& g, juce::Rectangle<float> cell, int chance, juce::Colour line, float alpha)
        {
            const float y = juce::jlimit (cell.getY(), cell.getBottom() - lineThickness, fillTop (cell, chance) - lineThickness * 0.5f);
            g.setColour (line.withAlpha (alpha));
            g.fillRect (cell.getX(), y, cell.getWidth(), lineThickness);
        }
    }

    int dragged (int startChance, float dyUp) noexcept
    {
        return juce::jlimit (0, StepSequencer::maxChance, startChance + juce::roundToInt (dyUp / pixelsPerPoint));
    }

    float fillTop (juce::Rectangle<float> cell, int chance) noexcept
    {
        const float share = (float) juce::jlimit (0, StepSequencer::maxChance, chance) / (float) StepSequencer::maxChance;
        return cell.getBottom() - share * cell.getHeight();
    }

    void paintOnFill (juce::Graphics& g, juce::Rectangle<float> cell, int chance, juce::Colour glow,
                      float wash, juce::Colour line)
    {
        const float lift = extraWash * juce::jmin (1.0f, (float) (StepSequencer::maxChance - chance) / rampPoints);
        g.setColour (glow.withAlpha (wash + lift));
        g.fillRect (cell.withTop (fillTop (cell, chance)));
        paintLine (g, cell, chance, line, lineAlpha);
    }

    void paintOffLine (juce::Graphics& g, juce::Rectangle<float> cell, int chance, juce::Colour line)
    {
        paintLine (g, cell, chance, line, offLineAlpha);
    }

    juce::Rectangle<float> tagBounds (juce::Rectangle<float> cell, int chance) noexcept
    {
        const float width  = juce::jmin (tagWidth, cell.getWidth());
        const float bottom = juce::jlimit (cell.getY() + tagHeight, cell.getBottom(), fillTop (cell, chance) - tagGap);
        return { cell.getCentreX() - width * 0.5f, bottom - tagHeight, width, tagHeight };
    }

    juce::String text (int chance)
    {
        return juce::String (juce::jlimit (0, StepSequencer::maxChance, chance)) + "%";
    }

    void paintTag (juce::Graphics& g, juce::Rectangle<float> cell, int chance)
    {
        const auto tag = tagBounds (cell, chance);
        g.setColour (neon::crt::screenCentre);
        g.fillRect (tag);
        g.setColour (neon::crt::phosphorDim);
        g.drawRect (tag, 1.0f);
        g.setColour (neon::crt::phosphor);
        g.setFont (neon::crt::labelFont (tagFontHeight, true));
        g.drawText (text (chance), tag, juce::Justification::centred, false);
    }
}
