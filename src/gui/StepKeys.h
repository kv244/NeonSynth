// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <array>
#include <functional>
#include "plugin/NeonSynthProcessor.h"

/**
    Step keys: the computer keyboard plays the sequencer's steps, so each step's note can be
    tried by hand before the pattern runs. Q W E R T Y U I are steps 1-8 and A S D F G H J K
    steps 9-16, laid out like the grid's two halves. A key plays its step's note, at the step's
    velocity, for as long as it is held, like a pad, whether or not the sequencer is running
    and whether or not the step is on (an off step keeps its note).

    The editor hands every key to keyPressed() and keyStateChanged(); a key with Ctrl, Alt or
    Cmd is left alone (those are shortcuts), and so is every key while a text field has the
    focus. The note is the one the step held when its key went down: changing the step while
    the key is held does not move the sounding note, and the release always ends the note that
    started. Two keys on steps with the same note share it: the note ends when the last of them
    comes up.

    Message thread only. The notes go to the processor's lock-free step-key queue (MidiRouter).
*/
class StepKeys
{
public:
    explicit StepKeys (NeonSynthProcessor& p) : processor (p) {}
    ~StepKeys()   { releaseAll(); }

    /** The step a key plays (0-15), or -1. Letters in either case. */
    static int stepForKey (int keyCode) noexcept;

    /** A key went down (or repeats). Returns true if it was a step key, which is then consumed. */
    bool keyPressed (const juce::KeyPress& key);

    /** Some key changed: releases every held step key that is no longer down.
        Returns true if one was released. */
    bool keyStateChanged();

    /** Releases every held step key (the window lost the keyboard, or is closing). */
    void releaseAll();

    /** The steps whose keys are held, bit n for step n (the grid lights them). */
    juce::uint32 getHeldSteps() const noexcept   { return heldMask; }

    /** Asks whether a key is down; KeyPress::isKeyCurrentlyDown unless a test replaces it. */
    std::function<bool (int keyCode)> isKeyDown = [] (int keyCode) { return juce::KeyPress::isKeyCurrentlyDown (keyCode); };

private:
    NeonSynthProcessor& processor;
    std::array<int, StepSequencer::numSteps> heldNote {};   // the note each held key started; meaningful where heldMask is set
    std::array<juce::uint8, StepSequencer::numMidiNotes> noteUsers {};   // how many held keys sound each note
    juce::uint32 heldMask = 0;

    void release (int step);

    JUCE_DECLARE_NON_COPYABLE (StepKeys)
};
