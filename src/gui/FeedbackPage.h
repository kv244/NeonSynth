// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include "gui/Page.h"

/**
    The FEEDBACK page (v1.14.0): one panel over the whole middle row, in its own colour
    (neon::hot), titled "> FEEDBACK". P1 draws the empty panel; P2 adds the four knobs (fbPitch,
    fbFold, fbDelay, fbTune) and the picture of the voice's loop inside contentArea(), as
    controls owned by this class and placed in layoutPage().
*/
class FeedbackPage : public Page
{
public:
    FeedbackPage();

    /** The panel: the whole page. */
    static inline const juce::Rectangle<int> panel = area;

    /** Where the page's controls go (design coordinates): the panel under its title row. */
    static juce::Rectangle<int> contentArea() noexcept   { return panel.reduced (16, 8).withTrimmedTop (30); }

    void layoutPage() override;
    void paintPanels (juce::Graphics& g) override;
    void paintLabels (juce::Graphics& g) override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FeedbackPage)
};
