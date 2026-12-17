// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include "plugin/NeonSynthProcessor.h"
#include "gui/VoiceLights.h"
#include "gui/HarmonyText.h"

/**
    The header's line under the voice lights (v1.16.2, layout-spec.md sections 2 and 3): the
    chord CHORD plays ("Cmaj7: C3 E3 G3 B3", the notes VOICES dropped in amber), or, while a
    control waits for a MIDI controller, MIDI learn's status in its place. v1.18.1: with CHORD
    Off it names the chord the hand holds, with SCALE on its place in the scale, and why a
    chord SCALE keeps silent (HarmonyText builds the words). With no chord sounding,
    CHORD on, STEPS off and the sequencer running, a dim hint says that the pattern plays single
    notes and how to give it chords (v1.17.0).

    The chord comes from the processor's lock-free snapshot (MidiRouter::ChordShown). When the
    keys are let go it stays as long as the voice lights still glow, so the name fades out with
    the notes rather than blinking off. It takes no clicks: the lights' tooltip and clicks are
    above it. Message thread only.
*/
class ChordReadout : public juce::Component
{
public:
    ChordReadout (NeonSynthProcessor& processor, const VoiceLeds& lights);

    /** The 30 Hz tick. `learnStatus` (MidiLearnOverlay::tick) replaces the chord while not empty. */
    void refresh (const juce::String& learnStatus);

    void paint (juce::Graphics& g) override;

    /** What the line shows now, as plain text (for the tests). */
    juce::String getText() const   { return status.isNotEmpty() ? status : ! line.empty() ? HarmonyText::plainText (line) : hint; }

private:
    NeonSynthProcessor& synthProcessor;
    const VoiceLeds& voiceLights;
    juce::AudioParameterChoice* keyParameter = nullptr;
    juce::AudioParameterChoice* scaleParameter = nullptr;
    std::atomic<float>* voiceCountValue = nullptr;
    juce::AudioParameterChoice* chordParameter = nullptr;
    juce::AudioParameterChoice* modeParameter = nullptr;
    std::atomic<float>* chordStepsValue = nullptr;
    std::atomic<float>* sequencerOnValue = nullptr;
    juce::String hintText() const;

    HarmonyText::Line line;              // "Cmaj7:", " C3 E3 G3", " (B3 dropped: VOICES 3)", "   V7 in C Major"
    juce::String status;                 // MIDI learn's, while armed
    juce::String hint;                   // CHORD on, STEPS off, RUN on: why the pattern plays no chords

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordReadout)
};
