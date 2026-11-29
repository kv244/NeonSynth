// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/FeedbackPage.h"
#include "gui/CrtFrame.h"

FeedbackPage::FeedbackPage() = default;

void FeedbackPage::layoutPage()
{
    // P2: the knobs and the loop picture, inside contentArea().
}

void FeedbackPage::paintPanels (juce::Graphics& g)
{
    neon::crt::frame::drawSection (g, panel.toFloat(), neon::hot, 30.0f);
}

void FeedbackPage::paintLabels (juce::Graphics& g)
{
    neon::crt::frame::drawTitle (g, "FEEDBACK", juce::Rectangle<int> (panel.getX() + 16, panel.getY() + 10, 300, 18).toFloat(), neon::hot);
}
