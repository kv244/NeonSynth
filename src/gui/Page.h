// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>

/**
    One page of the editor: the controls of the middle row, right of SOURCE, between
    the top row (SOURCE, the scope / SPECTRUM, OUTPUT) and the SEQUENCER. Everything else is on
    every page. PLAY (PlayPage) holds the ENVELOPE, FILTER and MODULATION panels; FEEDBACK
    (FeedbackPage) the voice's feedback loop; FX (FxPage, v1.15) the effects; GRAIN (GrainPage, v1.16.5) the grain cloud.

    A page is a transparent component covering exactly `area`. It owns its controls, is laid
    out (layoutPage) only while it is shown, and contributes its panels and static labels to
    the editor's cached backdrop (paintPanels, paintLabels), drawn in design coordinates. While
    shown, the editor calls refresh() from its 30 Hz timer.

    Adding a page: a class derived from Page, an entry in NeonSynthEditor::pages and a name in
    the PageBar's list (the order is the page's number: Ctrl+1, Ctrl+2, ...).
*/
class Page : public juce::Component
{
public:
    /** The middle row on the 1280 x 860 design grid: x 428 to 1264, y 356 to 630. */
    static inline const juce::Rectangle<int> area { 428, 356, 836, 274 };

    Page()
    {
        setInterceptsMouseClicks (false, true);   // only its controls take clicks
        setBounds (area);
    }

    /** Puts every control in its place (called when the page is shown, and on a new layout). */
    virtual void layoutPage() = 0;

    /** The page's panels, under the editor's glass clip, in design coordinates. */
    virtual void paintPanels (juce::Graphics&) {}

    /** The page's titles and labels, in design coordinates (cached with the backdrop). */
    virtual void paintLabels (juce::Graphics&) {}

    /** The editor's 30 Hz tick, while the page is shown: views and readouts follow the sound. */
    virtual void refresh() {}

    /** Set by the editor: the page's backdrop changed (a tab's colour); `designArea` to repaint. */
    std::function<void (juce::Rectangle<int>)> onBackdropChanged;

protected:
    /** setBounds in design coordinates: a page's code keeps the editor's grid. */
    static void place (juce::Component& c, juce::Rectangle<int> designBounds)
    {
        c.setBounds (designBounds - area.getPosition());
    }

    /** A rectangle of this page in design coordinates. */
    juce::Rectangle<int> designBounds (const juce::Component& c) const
    {
        return c.getBounds() + area.getPosition();
    }

    void backdropChanged (juce::Rectangle<int> designArea)
    {
        if (onBackdropChanged != nullptr)
            onBackdropChanged (designArea);
    }
};
