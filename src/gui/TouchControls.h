// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include "gui/NeonStyle.h"
#include "gui/LfoView.h"

/**
    The pressure over the last two seconds (v1.16.2): one trace, newest on the right, with a dot
    at now. It sits in the LFO picture's place on the MODULATION panel's TOUCH tab, so the hand
    on the key can see what the routes are being fed. Message thread only.
*/
class AtView : public juce::Component,
               public juce::SettableTooltipClient
{
public:
    AtView();

    /** Adds the pressure now (0..1); called by the 30 Hz timer, so the history is two seconds long. */
    void push (float pressure);

    void paint (juce::Graphics& g) override;

private:
    static constexpr int historyLength = 60;   // 2 s at the editor's 30 Hz
    std::array<float, historyLength> history {};
    int newest = 0;
    bool flat = true;   // every value 0: nothing new to draw

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AtView)
};

/**
    The MODULATION panel's TOUCH tab (v1.16.2): aftertouch. The LFO / TOUCH tab buttons, the
    PRESSURE bar and its readout, the pressure picture and the three routes (AT -> CUTOFF, AMP,
    VIBRATO), each in the place of the LFO control it stands in for, so switching tabs moves
    nothing else (layout-spec.md, section 1).

    PlayPage owns it and the components are PlayPage's children; PlayPage hides its own LFO
    controls while TOUCH is shown. Everything here runs on the message thread.
*/
class TouchControls
{
public:
    TouchControls (juce::Component& parent, juce::AudioProcessorValueTreeState& apvts);
    ~TouchControls();

    /** Called with 0 (LFO) or 1 (TOUCH) when a tab button is clicked. */
    std::function<void (int)> onTabChosen;

    /** Shows the TOUCH controls (true) or none of them (false); the tab buttons stay. */
    void showTab (int tab);

    /** Places everything; `pageOrigin` is the page's top left on the design grid. */
    void layout (juce::Point<int> pageOrigin);

    /** The TOUCH tab's painted labels (design coordinates); nothing while LFO is shown. */
    void paintLabels (juce::Graphics& g, int panelTop) const;

    /** The 30 Hz tick: the bar, the picture and the readouts follow the pressure. */
    void refresh (float pressure);

    /** Component IDs, for the editor tests' lists. */
    static constexpr const char* lfoTabId = "lfoTabButton";
    static constexpr const char* touchTabId = "touchTabButton";

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;

    int tabShown = 0;
    std::atomic<float>* cutoffValue = nullptr;
    std::atomic<float>* ampValue = nullptr;
    std::atomic<float>* vibratoValue = nullptr;

    juce::TextButton lfoTab { "LFO" }, touchTab { "TOUCH" };
    ControllerBar    pressureBar { false };
    juce::Label      pressureReadout;
    AtView           atView;
    juce::Slider     cutoffKnob, ampKnob, vibratoKnob;
    juce::Label      cutoffReadout, ampReadout, vibratoReadout;
    std::array<std::unique_ptr<SliderAttachment>, 3> attachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TouchControls)
};
