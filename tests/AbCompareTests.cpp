// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    A/B compare (v1.18.2, state/AbSnapshots.h, gui/AbCompare.h; layout-spec.md section 6).

      - a new processor hears A with B empty, and its output is untouched (no trim);
      - the first B copies the heard sound (nothing loads); a choice keeps the heard slot's edits
        and loads the other, its preset name, pattern, KEY and SCALE included, as a state load;
      - edits and preset loads act on the heard slot; A == B is seen when they are the same;
      - copy heard onto other, Copy A to B / Copy B to A / Clear B;
      - nothing of it is in the session, and choosing back and forth leaves the session as it was;
      - the loudness match: the louder slot is trimmed by the reference renders' difference, the
        trim reaches the audio as a glide, and the lit button's tooltip names it;
      - the control: [A] [B] [A>B] inside (474, 26, 90, 32), radio toggles, titles, tooltips, the
        copy button's label and state, the right-click menu, and the state surviving the editor.

    Build: cmake --build build --target AbCompareTests. On Linux it needs an X display (xvfb-run).
*/
#include "plugin/NeonSynthProcessor.h"
#include "gui/NeonSynthEditor.h"
#include "EditorTestSupport.h"
#include <cmath>

using namespace editortest;

namespace
{
    using Slot = AbSnapshots::Slot;
    constexpr double rate = 48000.0;
    constexpr int block = 512;

    void setParam (NeonSynthProcessor& p, const juce::String& id, float plain)
    {
        auto* param = p.getAPVTS().getParameter (id);
        param->setValueNotifyingHost (param->convertTo0to1 (plain));
    }

    float plain (NeonSynthProcessor& p, const juce::String& id)
    {
        auto* param = p.getAPVTS().getParameter (id);
        return param->convertFrom0to1 (param->getValue());
    }

    juce::MemoryBlock session (NeonSynthProcessor& p)
    {
        juce::MemoryBlock state;
        p.getStateInformation (state);
        return state;
    }

    /** RMS (dB) of a chord held for `seconds`, after `skipSeconds` (the glide, the attack). */
    float renderDb (NeonSynthProcessor& p, double seconds, double skipSeconds)
    {
        p.prepareToPlay (rate, block);
        juce::AudioBuffer<float> buffer (2, block);
        juce::MidiBuffer midi;
        double sum = 0.0;
        juce::int64 count = 0;
        const int total = (int) (rate * seconds), skip = (int) (rate * skipSeconds);
        for (int done = 0; done < total; done += block)
        {
            midi.clear();
            if (done == 0)
                for (const int note : { 48, 55, 64 })
                    midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0);
            p.processBlock (buffer, midi);
            if (done >= skip)
                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < block; ++i, ++count)
                        sum += (double) buffer.getSample (ch, i) * buffer.getSample (ch, i);
        }
        p.releaseResources();
        return count > 0 && sum > 0.0 ? (float) (10.0 * std::log10 (sum / (double) count)) : -200.0f;
    }

    void testSnapshots()
    {
        std::printf ("Snapshots: choose, copy, clear\n");
        NeonSynthProcessor p;
        auto& ab = p.getAbSnapshots();
        auto& presets = p.getPresetManager();

        check (ab.getHeard() == Slot::a && ! ab.isBSet() && ! ab.areEqual() && juce::exactlyEqual (ab.getTrimGain(), 1.0f),
               "a new processor: A heard, B empty, no trim");
        check (! ab.copy (Slot::b, Slot::a), "Copy B to A does nothing while B is empty");

        presets.loadFactory (3);
        const auto nameA = presets.getCurrentName();
        const auto before = session (p);
        const int loads = p.getStateLoadCount();
        check (ab.choose (Slot::b) && ab.getHeard() == Slot::b && ab.isBSet() && ab.areEqual(),
               "the first B: B set and heard, A == B");
        check (session (p) == before && p.getStateLoadCount() == loads && presets.getCurrentName() == nameA,
               "the first B copies the heard sound: nothing loads, the session is unchanged");
        check (ab.getNumMeasurements() == 0 && juce::exactlyEqual (ab.getTrimGain(), 1.0f), "A == B: no reference render, no trim");

        // Edits act on the heard slot (B).
        setParam (p, "cutoff", 400.0f);
        auto step = p.getSequencerStep (0);
        step.note = 40;
        p.setSequencerStep (0, step);
        ab.refresh (true);
        check (! ab.areEqual(), "an edit to B: A and B differ");

        check (ab.choose (Slot::a) && ab.getHeard() == Slot::a, "A chosen");
        check (std::abs (plain (p, "cutoff") - 400.0f) > 1.0f && p.getSequencerStep (0).note != 40 && presets.getCurrentName() == nameA,
               "A sounds as before B's edits: its cutoff, its pattern and its preset name");
        check (p.getStateLoadCount() == loads + 1, "choosing a slot is a state load (the pattern is part of the snapshot: UNDO starts afresh)");

        check (ab.choose (Slot::b) && std::abs (plain (p, "cutoff") - 400.0f) < 1.0f && p.getSequencerStep (0).note == 40,
               "B kept its edits: cutoff 400 Hz, step 1 note 40");

        // A preset load acts on the heard slot; the name box follows the heard slot.
        presets.loadFactory (7);
        const auto nameB = presets.getCurrentName();
        ab.choose (Slot::a);
        check (presets.getCurrentName() == nameA, "A shows its own preset's name (" + presets.getCurrentName() + ")");
        ab.choose (Slot::b);
        check (presets.getCurrentName() == nameB, "B shows the preset loaded into it (" + presets.getCurrentName() + ")");

        // KEY and SCALE are put back as they were, not kept by the preset scale lock.
        setParam (p, "seqScale", 1.0f);
        setParam (p, "seqKey", 5.0f);
        ab.choose (Slot::a);
        check (juce::roundToInt (plain (p, "seqScale")) == 0, "A's SCALE comes back (Off), the scale lock does not apply");
        ab.choose (Slot::b);
        check (juce::roundToInt (plain (p, "seqScale")) == 1 && juce::roundToInt (plain (p, "seqKey")) == 5, "B's KEY and SCALE come back");

        // [B>A]: the heard slot onto the other.
        const float cutoffB = plain (p, "cutoff");
        check (ab.copy (Slot::b, Slot::a) && ab.areEqual() && ab.getHeard() == Slot::b, "B>A: A == B, B still heard");
        ab.choose (Slot::a);
        check (juce::exactlyEqual (plain (p, "cutoff"), cutoffB) && presets.getCurrentName() == nameB && ab.areEqual(), "A is now B's sound");

        // Copy B to A while A is heard: B is loaded onto A.
        setParam (p, "cutoff", 2000.0f);
        ab.refresh (true);
        check (! ab.areEqual(), "A edited");
        check (ab.copy (Slot::b, Slot::a) && juce::exactlyEqual (plain (p, "cutoff"), cutoffB) && ab.areEqual() && ab.getHeard() == Slot::a,
               "Copy B to A while A is heard: B's sound loaded into A");

        // Clear B while B is heard: A is loaded and heard.
        setParam (p, "cutoff", 3000.0f);   // A edited again
        ab.choose (Slot::b);
        ab.clearB();
        check (! ab.isBSet() && ab.getHeard() == Slot::a && std::abs (plain (p, "cutoff") - 3000.0f) < 1.0f
                   && juce::exactlyEqual (ab.getTrimGain(), 1.0f),
               "Clear B while B is heard: A heard again with its edits, B empty, no trim");

        // Copy A to B with B empty: B set, A still heard.
        check (ab.copy (Slot::a, Slot::b) && ab.isBSet() && ab.getHeard() == Slot::a && ab.areEqual(), "Copy A to B with B empty: B set, A heard");
        ab.clearB();
    }

    void testNotInTheSession()
    {
        std::printf ("\nNothing of it is in the session\n");
        NeonSynthProcessor p;
        auto& ab = p.getAbSnapshots();
        const auto fresh = session (p);
        ab.choose (Slot::b);
        setParam (p, "cutoff", 500.0f);
        ab.choose (Slot::a);
        check (session (p) == fresh, "A after a compare saves exactly as before the compare");

        NeonSynthProcessor restored;
        restored.setStateInformation (fresh.getData(), (int) fresh.getSize());
        check (! restored.getAbSnapshots().isBSet() && restored.getAbSnapshots().getHeard() == Slot::a,
               "a session restored elsewhere has B empty");
        const auto text = session (p).toString();
        check (! text.containsIgnoreCase ("abCompare") && ! text.containsIgnoreCase ("snapshot"), "the session's XML names no A/B state");
        check (p.getParameters().size() == restored.getParameters().size(), "no new parameter");
    }

    void testDefaultsUntouched()
    {
        std::printf ("\nB empty: the output is untouched\n");
        NeonSynthProcessor fresh, compared;
        compared.getAbSnapshots().choose (Slot::b);    // then emptied again
        compared.getAbSnapshots().clearB();
        juce::AudioBuffer<float> a (2, block), b (2, block);
        juce::MidiBuffer midiA, midiB;
        fresh.prepareToPlay (rate, block);
        compared.prepareToPlay (rate, block);
        bool same = true;
        for (int n = 0; n < 40; ++n)
        {
            midiA.clear();
            midiB.clear();
            if (n == 0)
            {
                midiA.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
                midiB.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
            }
            fresh.processBlock (a, midiA);
            compared.processBlock (b, midiB);
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < block; ++i)
                    same = same && juce::exactlyEqual (a.getSample (ch, i), b.getSample (ch, i));
        }
        check (same, "after a compare and Clear B the output is the same, sample for sample, as a new processor's");
    }

    void testLoudnessMatch()
    {
        std::printf ("\nThe loudness match\n");
        NeonSynthProcessor p;
        auto& ab = p.getAbSnapshots();
        ab.choose (Slot::b);
        setParam (p, "gain", plain (p, "gain") - 6.0f);   // B 6 dB quieter
        const auto start = juce::Time::getMillisecondCounterHiRes();
        ab.refresh (true);
        check (! ab.areEqual() && juce::exactlyEqual (ab.getTrimDb(), 0.0f), "B, the quieter, is heard untrimmed");
        check (ab.describeTrim().isEmpty(), "no tooltip text without a trim");

        ab.choose (Slot::a);
        const auto ms = juce::Time::getMillisecondCounterHiRes() - start;
        check (std::abs (ab.getTrimDb() + 6.0f) < 0.5f, "A, 6 dB louder, is trimmed by " + juce::String (ab.getTrimDb(), 2) + " dB");
        check (ab.describeTrim() == "A: played " + juce::String (-ab.getTrimDb(), 1) + " dB quieter, to match B's loudness",
               "the tooltip text: " + ab.describeTrim());
        std::printf ("        (%d reference renders, %.0f ms for the two choices)\n", ab.getNumMeasurements(), ms);

        // The trim reaches the audio: A trimmed against an untrimmed copy of A's sound.
        NeonSynthProcessor reference;
        const auto state = session (p);
        reference.setStateInformation (state.getData(), (int) state.getSize());
        const float trimmed = renderDb (p, 1.0, 0.2);
        const float untrimmed = renderDb (reference, 1.0, 0.2);
        check (std::abs ((trimmed - untrimmed) - ab.getTrimDb()) < 0.1f,
               "the output is lower by the trim (" + juce::String (trimmed - untrimmed, 2) + " dB)");

        ab.choose (Slot::b);
        check (juce::exactlyEqual (ab.getTrimDb(), 0.0f) && juce::exactlyEqual (ab.getTrimGain(), 1.0f), "back to B: no trim");

        // The heard slot is measured again when it stops changing.
        setParam (p, "gain", plain (p, "gain") + 12.0f);   // B now 6 dB louder than A
        ab.refresh (true);
        check (std::abs (ab.getTrimDb() + 6.0f) < 0.5f, "B edited 6 dB louder than A: B trimmed by " + juce::String (ab.getTrimDb(), 2) + " dB");
        check (ab.describeTrim().startsWith ("B: played "), "the tooltip names B");

        ab.copy (Slot::b, Slot::a);
        check (juce::exactlyEqual (ab.getTrimDb(), 0.0f), "A == B: no trim");
    }

    void testControl()
    {
        std::printf ("\nThe control\n");
        NeonSynthProcessor processor;
        processor.setRateAndBufferSizeDetails (rate, block);
        std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditorAndMakeActive());
        editor->setSize (1280, 860);
        pump();
        auto& ed = *editor;
        auto* control = dynamic_cast<AbCompare*> (find (ed, "abCompare"));
        check (control != nullptr && boundsIn (ed, *control) == juce::Rectangle<int> (474, 26, 90, 32), "abCompare at (474, 26, 90, 32)");
        if (control == nullptr)
            return;
        auto& a = control->getButton (0);
        auto& b = control->getButton (1);
        auto& copyButton = control->getButton (2);

        juce::StringArray problems;
        for (auto* c : { &a, &b, &copyButton })
        {
            if (c->getComponentID().isNotEmpty())
                problems.add (c->getButtonText() + " has an ID");
            if (! control->getLocalBounds().contains (c->getBounds()))
                problems.add (c->getButtonText() + " outside");
        }
        check (problems.isEmpty() && a.getRight() <= b.getX() && b.getRight() <= copyButton.getX(),
               "[A] [B] [A>B] in order inside the control, without IDs" + (problems.isEmpty() ? juce::String() : " (" + problems.joinIntoString (", ") + ")"));
        check (boundsIn (ed, *find (ed, "hold")) == juce::Rectangle<int> (568, 26, 46, 32)
                   && boundsIn (ed, *find (ed, "scanlinesButton")) == juce::Rectangle<int> (776, 92, 88, 28),
               "HOLD at (568, 26, 46, 32), SCANLINES in the view's tab row at (776, 92, 88, 28)");

        check (a.getToggleState() && ! b.getToggleState() && ! copyButton.isEnabled() && copyButton.getButtonText() == "A>B",
               "fresh: A lit, B unlit, [A>B] disabled");
        check (a.getTitle() == "Compare A" && b.getTitle() == "Compare B" && copyButton.getTitle() == "Copy A to B", "accessibility titles");
        // (JUCE gives a button in a radio group the accessibility radio role; an editor off the desktop has no handler to ask.)
        check (a.getRadioGroupId() != 0 && a.getRadioGroupId() == b.getRadioGroupId() && a.isToggleable() && b.isToggleable(),
               "A and B are radio toggles");
        check (a.getWantsKeyboardFocus() && b.getWantsKeyboardFocus(), "A and B focusable (Space and Return press them)");
        check (a.getTooltip() == "A: one of two versions of the sound to compare. Click to hear it", "A's tooltip");
        check (b.getTooltip() == "B: click to copy the sound into B and hear it; then change B and click A and B to compare", "B's tooltip while empty");
        check (b.findColour (juce::TextButton::textColourOffId).getFloatAlpha() < 0.4f, "B dim while empty");

        b.triggerClick();
        pump();
        check (b.getToggleState() && ! a.getToggleState() && copyButton.getButtonText() == "B>A" && ! copyButton.isEnabled()
                   && copyButton.getTitle() == "Copy B to A",
               "B clicked: B lit, [B>A] disabled (A == B)");
        check (copyButton.getTooltip() == "Copy B to A: A becomes the sound you hear now", "the copy button's tooltip");

        setParam (processor, "cutoff", 600.0f);
        processor.getAbSnapshots().refresh (true);
        pump();
        check (copyButton.isEnabled() && copyButton.getWantsKeyboardFocus(), "B edited: [B>A] enabled and focusable");

        // The right-click menu.
        const auto menu = control->createMenu();
        juce::StringArray items;
        for (juce::PopupMenu::MenuItemIterator it (menu); it.next();)
            items.add (it.getItem().text + (it.getItem().isEnabled ? "" : " (off)"));
        check (items.joinIntoString ("|") == "Copy A to B|Copy B to A|Clear B", "the menu: " + items.joinIntoString (", "));

        // The state survives the editor.
        processor.editorBeingDeleted (editor.get());
        editor.reset();
        pump();
        check (processor.getAbSnapshots().isBSet() && processor.getAbSnapshots().getHeard() == Slot::b, "closing the editor keeps A and B");
        editor.reset (processor.createEditorAndMakeActive());
        pump();
        auto* again = dynamic_cast<AbCompare*> (find (*editor, "abCompare"));
        check (again != nullptr && again->getButton (1).getToggleState() && again->getButton (2).isEnabled(),
               "a new editor shows B heard and the copy button enabled");

        if (again != nullptr)
        {
            again->menuItemChosen (AbCompare::clearB);
            pump();
            check (again->getButton (0).getToggleState() && ! again->getButton (2).isEnabled()
                       && again->getButton (1).getTooltip().startsWith ("B: click to copy"),
                   "Clear B from the menu: A lit, B empty again");
        }
        processor.editorBeingDeleted (editor.get());
        editor.reset();
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    testSnapshots();
    testNotInTheSession();
    testDefaultsUntouched();
    testLoudnessMatch();
    testControl();
    return finish();
}
