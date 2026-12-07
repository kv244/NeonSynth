// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include "gui/NeonStyle.h"
#include "plugin/Chord.h"

/**
    CHORD's menu (v1.16.2), in the SEQUENCER's pattern row right of UNDO, beside KEY and SCALE
    which Diatonic uses (layout-spec.md, section 2). Amber like the rate and mode boxes; the
    entries are the parameter's own, in its order. Message thread only.
*/
class ChordBox : public juce::ComboBox
{
public:
    explicit ChordBox (juce::AudioProcessorValueTreeState& apvts)
    {
        for (auto id : { juce::ComboBox::outlineColourId, juce::ComboBox::textColourId, juce::ComboBox::arrowColourId })
            setColour (id, neon::amber);
        addItemList (Chord::typeNames(), 1);
        setTooltip ("CHORD: each key plays a chord with that key as its root; the newest key wins. "
                    "Diatonic builds the chord from KEY and SCALE. VOICES limits how many notes sound: the top notes drop first");
        setComponentID ("chord");   // a control carries its parameter's ID (EditorTests, MIDI learn)
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "chord", *this);
    }

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordBox)
};

/**
    CHORD STEPS (v1.17.0): the latching STEPS button right of the CHORD menu. Lit, the sequencer's
    steps and the step keys play chords too; unlit (the default) CHORD stays on the keyboard, as
    in v1.16.2. Amber and latching like RUN and SYNC. Message thread only.
*/
class ChordStepsButton : public juce::TextButton
{
public:
    explicit ChordStepsButton (juce::AudioProcessorValueTreeState& apvts) : juce::TextButton ("STEPS")
    {
        setClickingTogglesState (true);
        setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
        setColour (juce::TextButton::buttonOnColourId, neon::amber.withAlpha (0.30f));
        setColour (juce::TextButton::textColourOffId,  neon::amber.withAlpha (0.55f));
        setColour (juce::TextButton::textColourOnId,   neon::amber);
        setColour (juce::ComboBox::outlineColourId,    neon::amber.withAlpha (0.6f));
        setTooltip ("CHORD STEPS: lit, the sequencer's steps and the step keys (Q-I, A-K) play the chord too, "
                    "each note as a root. Unlit, only the keyboard plays chords");
        setComponentID ("chordSteps");   // a control carries its parameter's ID (EditorTests, MIDI learn)
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "chordSteps", *this);
    }

private:
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordStepsButton)
};
