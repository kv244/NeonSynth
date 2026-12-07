// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>

/**
    The page tabs in the header: [PLAY] [FEEDBACK], drawn like the other header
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

    /**
        Dims a tab whose page does nothing at the moment (GRAIN while the source is not Granular),
        as the editor dims a source's controls while another source plays: the tab stays readable
        and still works, so the page can be looked at first. While dimmed, `why` ends its hint.
    */
    void setDimmed (int page, bool dimmed, const juce::String& why);

    /** A dimmed tab's alpha: the editor's for a control that does nothing at the moment. */
    static constexpr float dimmedAlpha = 0.45f;

    /** The bar's width: the tabs and the gaps between them. */
    int getTotalWidth() const noexcept;

    void resized() override;

    static constexpr int gap = 4;

private:
    std::vector<std::unique_ptr<juce::TextButton>> buttons;
    std::vector<int> widths;
    juce::StringArray hints;   // each tab's own hint, with its shortcut

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PageBar)
};
