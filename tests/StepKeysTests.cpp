// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    Step keys (v1.16.1): the computer keyboard plays the sequencer's steps, through the editor
    and the processor, with no host. RouterTests checks the MIDI the router makes of them; this
    checks the editor's side and that the synth plays and releases the note.

      - Q W E R T Y U I are steps 1-8 and A S D F G H J K steps 9-16, in either case; other
        letters are not step keys.
      - A step key plays its step's note at the step's velocity while held, and the grid lights
        the step; the key repeating does not start it again; letting go releases it.
      - An off step plays its note too; the sequencer does not need to run.
      - Ctrl, Alt and Cmd keys are shortcuts, never step keys.
      - Two keys on steps with the same note: the note ends when the last of them is up.
      - Closing the editor releases a key still held.
      - In the Standalone the editor takes the keyboard when its window has it, with no click first
        (a JUCE window takes the focus itself when it opens); it leaves a text field's focus alone.
      - At MONO with LEGATO, a MIDI key and a step key held together and let go in either order
        leave nothing sounding (a step key stays out of the keyboard's legato stack).

    Part of the offscreen editor tests (see EditorTests.cpp); on Linux it needs an X display.
*/
#include "EditorTestHelpers.h"
#include "DesktopWindowSupport.h"
#include "gui/NeonSynthEditor.h"
#include <set>

using namespace editortest;

namespace
{
    /** Renders `seconds` of audio in 512-sample blocks, with no MIDI from the host. */
    void render (NeonSynthProcessor& processor, double seconds)
    {
        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer none;
        for (int done = 0; done < (int) (seconds * 48000.0); done += 512)
        {
            buffer.clear();
            processor.processBlock (buffer, none);
        }
    }

    /** True if a voice is playing `note` and has not been released. */
    bool sounding (const NeonSynthProcessor& processor, int note)
    {
        for (const auto& v : processor.getVoiceViews())
            if (v.active.load() && v.note.load() == note && v.secondsSinceOff.load() < 0.0f)
                return true;
        return false;
    }
}

int main()
{
    std::printf ("Step keys\n");
    check (StepKeys::stepForKey ('Q') == 0 && StepKeys::stepForKey ('i') == 7
               && StepKeys::stepForKey ('A') == 8 && StepKeys::stepForKey ('k') == 15,
           "Q, I, A and K are steps 1, 8, 9 and 16, in either case");
    check (StepKeys::stepForKey ('Z') < 0 && StepKeys::stepForKey ('L') < 0 && StepKeys::stepForKey ('1') < 0,
           "Z, L and 1 are not step keys");

    EditorFixture fixture;
    if (! fixture.open())
        return 1;
    auto& processor = fixture.processor;
    auto* ed = dynamic_cast<NeonSynthEditor*> (fixture.editor.get());
    if (ed == nullptr)
    {
        std::printf ("FAIL  the editor is not a NeonSynthEditor\n");
        return 1;
    }

    // The keys the test holds down, in place of the real keyboard's state.
    std::set<int> down;
    auto& keys = ed->getStepKeys();
    keys.isKeyDown = [&down] (int keyCode) { return down.count (keyCode) > 0; };
    const auto press = [&] (int keyCode, juce::ModifierKeys mods = {})
    {
        down.insert (keyCode);
        return ed->keyPressed (juce::KeyPress (keyCode, mods, 0));
    };
    const auto letGo = [&] (int keyCode)
    {
        down.erase (keyCode);
        return ed->keyStateChanged (false);
    };

    processor.setSequencerStep (0, { false, 69, 90 });   // step 1: off, A4
    processor.setSequencerStep (1, { true, 69, 50 });    // step 2: on, also A4
    processor.setSequencerStep (8, { true, 48, 100 });   // step 9: C3

    check (press ('Q'), "Q is taken by the editor");
    check (keys.getHeldSteps() == 1u, "step 1 is held");
    render (processor, 0.05);
    check (sounding (processor, 69), "the off step's note sounds, with the sequencer stopped");
    check (press ('Q') && keys.getHeldSteps() == 1u, "Q repeating while held changes nothing");

    check (! letGo ('X'), "another key coming up releases nothing");
    check (letGo ('Q') && keys.getHeldSteps() == 0u, "Q up releases step 1");
    render (processor, 0.05);
    check (! sounding (processor, 69), "and its note is released");

    check (! press ('A', juce::ModifierKeys::ctrlModifier) && ! press ('A', juce::ModifierKeys::altModifier)
               && keys.getHeldSteps() == 0u,
           "Ctrl+A and Alt+A are not step keys");
    down.clear();

    press ('Q');
    press ('W');
    render (processor, 0.05);
    check (keys.getHeldSteps() == 3u && sounding (processor, 69), "Q and W, both on A4: steps 1 and 2 held, A4 sounds");
    letGo ('Q');
    render (processor, 0.05);
    check (sounding (processor, 69), "Q up while W is held: A4 goes on");
    letGo ('W');
    render (processor, 0.05);
    check (! sounding (processor, 69), "W up as well: A4 ends");

    press ('a');
    render (processor, 0.05);
    check (keys.getHeldSteps() == (1u << 8) && sounding (processor, 48), "a (lower case) plays step 9's C3");
    fixture.editor.reset();   // closing the window with the key held
    render (processor, 0.05);
    check (! sounding (processor, 48), "closing the editor releases a key still held");

    // MONO + LEGATO: a MIDI key (C4) and a step key (step 2, A4) held together, let go in each order.
    const auto setParam = [&processor] (const char* id, float value)
    {
        auto* param = processor.getAPVTS().getParameter (id);
        param->setValueNotifyingHost (param->convertTo0to1 (value));
    };
    setParam ("voiceCount", 1.0f);
    setParam ("legato", 1.0f);
    setParam ("sustain", 1.0f);
    const auto midiBlock = [&processor] (const juce::MidiMessage& m)
    {
        juce::AudioBuffer<float> buffer (2, 512);
        juce::MidiBuffer midi;
        midi.addEvent (m, 0);
        processor.processBlock (buffer, midi);
    };
    const auto anySounding = [&processor]
    {
        for (const auto& v : processor.getVoiceViews())
            if (v.active.load() && v.secondsSinceOff.load() < 0.0f)
                return true;
        return false;
    };
    for (const bool stepKeyFirst : { true, false })
    {
        midiBlock (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100));
        processor.playStepKey (69, 100);
        render (processor, 0.05);
        if (stepKeyFirst)
        {
            processor.playStepKey (69, 0);
            render (processor, 0.05);
            midiBlock (juce::MidiMessage::noteOff (1, 60));
        }
        else
        {
            midiBlock (juce::MidiMessage::noteOff (1, 60));
            processor.playStepKey (69, 0);
        }
        render (processor, 0.05);
        check (! anySounding(), stepKeyFirst ? "MONO + LEGATO: step key up, then the MIDI key: nothing left sounding"
                                                       : "MONO + LEGATO: MIDI key up, then the step key: nothing left sounding");
    }

    std::printf ("\nThe Standalone's window has the keyboard\n");
    {
        desktoptest::ignoreXErrorsLikeAJuceApplication();
        juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Standalone);
        NeonSynthProcessor standalone;
        juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined);
        standalone.getMidiLearn().setDefaultFile ({});
        juce::DocumentWindow window ("Step keys", juce::Colours::black, juce::DocumentWindow::closeButton);
        window.setContentOwned (standalone.createEditorAndMakeActive(), true);
        auto* editor = window.getContentComponent();
        juce::TextEditor field;
        editor->addAndMakeVisible (field);
        const auto waitFor = [] (auto&& condition)
        {
            for (int waited = 0; ! condition() && waited < 3000; waited += 20)
                pump (20);
            return condition();
        };

        window.setVisible (true);
        window.toFront (true);
        window.grabKeyboardFocus();
        if (waitFor ([] { return juce::Process::isForegroundProcess(); }))
        {
            // Test programs running side by side share the display: one may take the focus for a moment.
            const auto editorHasIt = [&window, editor]
            {
                if (! juce::Process::isForegroundProcess())
                    window.toFront (true);
                return editor->hasKeyboardFocus (false);
            };
            check (waitFor (editorHasIt), "the editor takes it from the window, with no click");
            field.grabKeyboardFocus();
            pump (200);
            check (! editor->hasKeyboardFocus (false), "but not from a text field");
        }
        else
        {
            std::printf ("  SKIP  this display gives the window no focus\n");
        }
        standalone.editorBeingDeleted (dynamic_cast<juce::AudioProcessorEditor*> (editor));   // as the Standalone's own window does
    }

    return finish();
}
