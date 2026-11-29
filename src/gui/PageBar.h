// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>

/**
    The page tabs in the header (v1.14.0): [PLAY] [FEEDBACK], drawn like the other header
    buttons, the chosen one lit like SCANLINES when it is on. The editor owns the pages and the
    state; the bar only reports a click (onChoose) and shows what it is told (setShown).

    Each tab is a TextButton with the component ID "<name>PageTab" in lower case ("playPageTab",
    "feedbackPageTab"); its width comes from the editor (tabWidths), so the text fits.
*/
class PageBar : public juce::Component
{
public:
    struct Tab { const char* name; const char* hint; int width; };

    explicit PageBar (std::initializer_list<Tab> tabs);

    /** Called with the page's number (0 = the first tab) when a tab is clicked. */
    std::function<void (int)> onChoose;

    /** Lights the tab of the page shown (no callback). */
    void setShown (int page);

    /** The bar's width: the tabs and the gaps between them. */
    int getTotalWidth() const noexcept;

    void resized() override;

    static constexpr int gap = 4;

private:
    std::vector<std::unique_ptr<juce::TextButton>> buttons;
    std::vector<int> widths;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PageBar)
};
