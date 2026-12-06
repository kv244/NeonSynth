// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/StepKeys.h"

namespace
{
    // Steps 1-8 on the top letter row, 9-16 on the row under it.
    constexpr const char* stepKeyLetters = "QWERTYUIASDFGHJK";

    // The key code JUCE gives to the key with this step's letter (always upper case).
    int keyCodeForStep (int step) noexcept   { return (int) (unsigned char) stepKeyLetters[step]; }
}

int StepKeys::stepForKey (int keyCode) noexcept
{
    if (keyCode >= 'a' && keyCode <= 'z')
        keyCode -= 'a' - 'A';
    for (int step = 0; step < StepSequencer::numSteps; ++step)
        if (keyCodeForStep (step) == keyCode)
            return step;
    return -1;
}

bool StepKeys::keyPressed (const juce::KeyPress& key)
{
    const auto mods = key.getModifiers();
    if (mods.isCtrlDown() || mods.isAltDown() || mods.isCommandDown())
        return false;   // a shortcut, not a step key
    if (dynamic_cast<juce::TextEditor*> (juce::Component::getCurrentlyFocusedComponent()) != nullptr)
        return false;   // typing in a text field

    const int step = stepForKey (key.getKeyCode());
    if (step < 0)
        return false;

    const auto bit = 1u << step;
    if ((heldMask & bit) != 0)
        return true;   // the key repeating while held: the note goes on

    const auto s = processor.getSequencerStep (step);
    const int note = juce::jlimit (0, StepSequencer::numMidiNotes - 1, s.note);
    if (! processor.playStepKey (note, juce::jlimit (1, StepSequencer::maxMidiValue, s.velocity)))
        return true;   // the queue is full (no audio running): nothing sounds, so nothing to release

    heldNote[(size_t) step] = note;
    ++noteUsers[(size_t) note];
    heldMask |= bit;
    return true;
}

bool StepKeys::keyStateChanged()
{
    bool released = false;
    for (int step = 0; step < StepSequencer::numSteps; ++step)
        if ((heldMask & (1u << step)) != 0 && ! isKeyDown (keyCodeForStep (step)))
        {
            release (step);
            released = true;
        }
    return released;
}

void StepKeys::releaseAll()
{
    for (int step = 0; step < StepSequencer::numSteps; ++step)
        if ((heldMask & (1u << step)) != 0)
            release (step);
}

void StepKeys::release (int step)
{
    heldMask &= ~(1u << step);
    const int note = heldNote[(size_t) step];
    auto& users = noteUsers[(size_t) note];
    if (users == 0)
        return;
    --users;
    if (users == 0)
        processor.playStepKey (note, 0);   // the last key on this note is up
}
