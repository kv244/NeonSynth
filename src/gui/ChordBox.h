// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include "gui/NeonStyle.h"
#include "plugin/Chord.h"
#include "plugin/Harmony.h"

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
                    "Diatonic builds the chord from KEY and SCALE. VOICES limits how many notes sound: the top notes drop first. "
                    "With SCALE on, a chord with a note outside the scale is silent; greyed types never fit");
        setComponentID ("chord");   // a control carries its parameter's ID (EditorTests, MIDI learn)
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "chord", *this);
    }

    /** v1.18.2 scale-only chords: CHORD types SCALE cannot make on any of its roots are greyed
        (Aug triad and Dim 7 in Major), and a last line says why. The value itself may still be
        one of them (a preset, the host): then the closed box dims. The editor's timer calls this. */
    void setScale (StepSequencer::Scale newScale)
    {
        if (newScale == scale && hasSetScale)
            return;
        scale = newScale;
        hasSetScale = true;
        bool anyGreyed = false;
        for (int t = 0; t < Chord::numTypes; ++t)
        {
            const bool can = Harmony::scaleCanMake ((Chord::Type) t, scale);
            setItemEnabled (t + 1, can);
            anyGreyed = anyGreyed || ! can;
        }
        auto* menu = getRootMenu();
        if (anyGreyed && ! hasGreyedNote)
        {
            menu->addSeparator();
            menu->addItem (greyedNoteId, "greyed: not in scale", false);
            hasGreyedNote = true;
        }
        else if (! anyGreyed && hasGreyedNote)
        {
            // JUCE has no single-item removal: rebuild the list, keeping the value.
            const int id = getSelectedId();
            clear (juce::dontSendNotification);
            addItemList (Chord::typeNames(), 1);
            setSelectedId (id, juce::dontSendNotification);
            hasGreyedNote = false;
        }
        updateDimming();
    }

    /** True when the value is a type the scale cannot make (the box is dimmed; for tests). */
    bool isValueOutsideScale() const noexcept
    {
        return ! Harmony::scaleCanMake ((Chord::Type) juce::jmax (0, getSelectedId() - 1), scale);
    }

private:
    static constexpr int greyedNoteId = 99;   // after the 14 choices, so the attachment's index mapping is untouched
    StepSequencer::Scale scale = StepSequencer::Scale::off;
    bool hasSetScale = false;
    bool hasGreyedNote = false;

    void updateDimming()
    {
        const auto colour = isValueOutsideScale() ? neon::amber.withAlpha (0.55f) : neon::amber;
        for (auto id : { juce::ComboBox::textColourId, juce::ComboBox::arrowColourId })
            setColour (id, colour);
    }

    void valueChanged (juce::Value& v) override
    {
        juce::ComboBox::valueChanged (v);
        updateDimming();
    }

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
