// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include "gui/NeonStyle.h"
#include "sequencer/Arpeggiator.h"

/**
    ARP and ARP OCT (v1.18.3), the arpeggiator's two menus in the SEQUENCER's pattern row, between
    FIND and CHORD (layout-spec.md, sections 1 to 3). Amber like CHORD; the entries are the
    parameters' own, in their order.

    refresh() dims what has no effect at the moment: ARP OCT while ARP is Off, MODE and CHORD STEPS
    while ARP plays. All of them stay settable, and MODE and STEPS say why in their hint.
    Message thread only.
*/
class ArpControls
{
public:
    explicit ArpControls (juce::AudioProcessorValueTreeState& apvts)
    {
        setUp (order, "arp", "Arp", Arpeggiator::orderNames(),
               "ARP: the keys you hold give the pitches, one at a time, and the pattern gives the rhythm. "
               "It runs while a key is held (or latched by HOLD), without RUN. "
               "With CHORD on, the newest key's chord gives the pitches");
        juce::StringArray octaveNames;
        for (int n = 1; n <= Arpeggiator::maxOctaves; ++n)
            octaveNames.add (juce::String (n) + " oct");
        setUp (octaves, "arpOct", "Arp Octaves", octaveNames,
               "ARP OCT: repeats the held notes over 1 to 4 octaves, going up. It takes effect while ARP is on");
        orderAttachment   = std::make_unique<Attachment> (apvts, "arp", order);
        octavesAttachment = std::make_unique<Attachment> (apvts, "arpOct", octaves);
    }

    void addTo (juce::Component& parent)
    {
        parent.addAndMakeVisible (order);
        parent.addAndMakeVisible (octaves);
    }

    /** In design units, right of the painted "ARP" (832, 692, 24 x 20). */
    void layout()
    {
        order.setBounds   (860, 690, 96, 24);
        octaves.setBounds (960, 690, 68, 24);
    }

    /** The editor's timer. `playing`: ARP is on and ENTER does not pause it (NeonSynthProcessor::isArpOn()). */
    void refresh (bool playing, juce::ComboBox& mode, juce::Button& chordSteps, float unusedAlpha)
    {
        octaves.setAlpha (order.getSelectedItemIndex() > 0 ? 1.0f : unusedAlpha);
        if (std::exchange (wasPlaying, playing) == playing)
            return;
        dim (mode, modeHint, playing, unusedAlpha, "MODE has no effect while ARP is on: in every mode the keys go to the ARP");
        dim (chordSteps, chordStepsHint, playing, unusedAlpha,
             "CHORD STEPS has no effect while ARP is on: the ARP takes its pitches from the keys. "
             "The step keys play single notes");
    }

private:
    using Attachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    static void setUp (juce::ComboBox& box, const char* parameterId, const char* title, const juce::StringArray& items, const char* hint)
    {
        for (auto id : { juce::ComboBox::outlineColourId, juce::ComboBox::textColourId, juce::ComboBox::arrowColourId })
            box.setColour (id, neon::amber);
        box.addItemList (items, 1);
        box.setTooltip (hint);
        box.setTitle (title);                // for screen readers
        box.setComponentID (parameterId);    // a control carries its parameter's ID (EditorTests, MIDI learn)
    }

    /** Dims a control and swaps its hint, or gives back the hint it had. */
    template <typename Control>
    static void dim (Control& control, juce::String& ownHint, bool unused, float unusedAlpha, const char* unusedHint)
    {
        if (unused)
            ownHint = control.getTooltip();
        control.setAlpha (unused ? unusedAlpha : 1.0f);
        control.setTooltip (unused ? juce::String (unusedHint) : ownHint);
    }

    juce::ComboBox order, octaves;
    std::unique_ptr<Attachment> orderAttachment, octavesAttachment;
    bool wasPlaying = false;
    juce::String modeHint, chordStepsHint;   // theirs, while ARP's stand in for them

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ArpControls)
};
