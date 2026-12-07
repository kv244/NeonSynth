// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/PageBar.h"
#include "gui/NeonStyle.h"

PageBar::PageBar (std::initializer_list<Tab> tabs)
{
    setInterceptsMouseClicks (false, true);
    int index = 0;
    for (const auto& tab : tabs)
    {
        auto button = std::make_unique<juce::TextButton> (tab.name);
        button->setClickingTogglesState (true);
        button->setRadioGroupId (4);
        // As SCANLINES and HOLD: dim when off, lit and filled when chosen.
        button->setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
        button->setColour (juce::TextButton::buttonOnColourId, neon::cyan.withAlpha (0.25f));
        button->setColour (juce::TextButton::textColourOffId,  neon::cyan.withAlpha (0.55f));
        button->setColour (juce::TextButton::textColourOnId,   neon::cyan);
        button->setColour (juce::ComboBox::outlineColourId,    neon::cyan.withAlpha (0.6f));
        hints.add (juce::String (tab.hint) + " (Ctrl+" + juce::String (index + 1) + ")");
        button->setTooltip (hints[index]);
        button->setComponentID (juce::String (tab.name).toLowerCase() + "PageTab");
        auto* raw = button.get();
        button->onClick = [this, raw, index]
        {
            if (raw->getToggleState() && onChoose != nullptr)
                onChoose (index);
        };
        addAndMakeVisible (*button);
        buttons.push_back (std::move (button));
        widths.push_back (tab.width);
        ++index;
    }
}

void PageBar::setShown (int page)
{
    for (size_t i = 0; i < buttons.size(); ++i)
        buttons[i]->setToggleState ((int) i == page, juce::dontSendNotification);
}

void PageBar::setDimmed (int page, bool dimmed, const juce::String& why)
{
    if (! juce::isPositiveAndBelow (page, (int) buttons.size()))
        return;
    auto& button = *buttons[(size_t) page];
    button.setAlpha (dimmed ? dimmedAlpha : 1.0f);
    button.setTooltip (dimmed ? hints[page] + ". Dimmed: " + why : hints[page]);
}

int PageBar::getTotalWidth() const noexcept
{
    int total = 0;
    for (const int w : widths)
        total += w;
    return total + gap * juce::jmax (0, (int) widths.size() - 1);
}

void PageBar::resized()
{
    int x = 0;
    for (size_t i = 0; i < buttons.size(); ++i)
    {
        buttons[i]->setBounds (x, 0, widths[i], getHeight());
        x += widths[i] + gap;
    }
}
