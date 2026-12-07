// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include "plugin/NeonSynthProcessor.h"

/**
    MIDI learn in the window (v1.16.2, layout-spec.md section 3): the right-click menu (LEARN,
    FORGET, Load MiniLab 3 map, Forget all), the CC tags on learnt controls and the blinking
    outline on the control waiting for a controller.

    One transparent component over the whole content, above the pages and controls and below
    the help page, so no control's own code changes. Its hitTest() says yes only to a popup
    click (right button, or Ctrl-click on macOS) over a control that carries a parameter's ID:
    hover, left clicks, wheels and the right-drags of the step grid and the views go straight
    to what is under it. The native peer sets ModifierKeys::currentModifiers before it
    hit-tests a mouse-down, on every platform JUCE 8 supports.

    The mapping itself is the processor's MidiLearn; this only shows it and asks it to change.
    Message thread only.
*/
class MidiLearnOverlay : public juce::Component
{
public:
    /** `content` is the editor's design-grid component this overlay covers (and is a child of). */
    MidiLearnOverlay (NeonSynthProcessor& processor, juce::Component& content);

    bool hitTest (int x, int y) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void paint (juce::Graphics& g) override;

    /** The editor's 30 Hz tick: writes new mappings to the session, repaints the marks when they
        change, blinks the armed outline and gives up an arm after 10 s. Returns the header's
        status text while a control is armed, else an empty string. */
    juce::String tick();

    /** Esc: cancels an arm. True if there was one to cancel. */
    bool cancelArm();

    /** The learnable control at a point of the content (its parameter's ID on it), or null. */
    juce::Component* learnableAt (juce::Point<int> contentPoint);

    /** The index into getParameters() of the parameter a component's ID names, or -1. */
    int parameterIndexOf (const juce::Component& c) const;

    /** The right-click menu for a parameter, and what each item does (for the tests too). */
    enum MenuItem { learnItem = 2, forgetItem = 3, miniLabItem = 4, forgetAllItem = 5 };
    juce::PopupMenu menuFor (int parameterIndex);
    void perform (int menuItem, int parameterIndex);

    /** Where the CC tag of a control goes, in content coordinates (15 x 9; 19 wide for 100+). */
    static juce::Rectangle<int> tagArea (const juce::Component& control, juce::Rectangle<int> bounds, int controller);

private:
    struct Learnable { int index; juce::Component* control; };

    void findLearnables();
    juce::Component* shownControlFor (int parameterIndex);
    bool isShownInContent (const juce::Component& c) const;
    juce::Rectangle<int> boundsOf (const juce::Component& c) const;
    juce::Rectangle<int> armedArea (int parameterIndex);
    juce::String shortName (int parameterIndex) const;
    int mappedCount() const;
    static juce::Colour hueOf (const juce::Component& c);

    NeonSynthProcessor& synthProcessor;
    juce::Component& content;
    std::map<juce::String, int> indexById;
    std::vector<Learnable> learnables;   // found once, on first use (the controls exist for the editor's life)
    bool searched = false;
    bool searching = false;              // hitTest says no while learnableAt looks under this overlay

    int lastChange = -1, lastArmed = -1;
    juce::uint32 armedSince = 0;
    bool blinkOn = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MidiLearnOverlay)
};
