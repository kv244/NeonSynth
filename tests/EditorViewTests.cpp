// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    The views you drag in: the step grid, the CHOP strip, the sample view and sample loading, the envelope view and its tabs.

    Part of the offscreen editor tests (see EditorTests.cpp for how they work); shares
    EditorTestHelpers.h. On Linux it needs an X display (in CI: xvfb-run).
*/
#include "EditorTestHelpers.h"

using namespace editortest;

int main()
{
    EditorFixture fixture;
    if (! fixture.open())
        return 1;
    [[maybe_unused]] auto& processor = fixture.processor;
    [[maybe_unused]] auto& editor = fixture.editor;
    [[maybe_unused]] auto& ed = *fixture.editor;
    [[maybe_unused]] auto& gestures = fixture.gestures;
    [[maybe_unused]] auto& mouse = fixture.mouse;
    [[maybe_unused]] const int openedWidth = fixture.openedWidth, openedHeight = fixture.openedHeight;

    //==========================================================================
    std::printf ("\nStep grid\n");
    if (auto* grid = find (ed, "stepGrid"))
    {
        const auto cell = [grid] (int step)
        {
            const float w = (float) grid->getWidth() / (float) StepSequencer::numSteps;
            return juce::Point<float> (w * ((float) step + 0.5f), (float) grid->getHeight() * 0.5f);
        };
        const auto step3 = processor.getSequencerStep (3);
        mouse.click (*grid, cell (3));
        check (processor.getSequencerStep (3).on != step3.on, "click toggles step 4");

        const auto step5 = processor.getSequencerStep (5);
        mouse.down (*grid, cell (5));
        mouse.drag (*grid, cell (5).translated (0.0f, -30.0f));
        mouse.up (*grid, cell (5).translated (0.0f, -30.0f), true);
        check (processor.getSequencerStep (5).note == step5.note + 5, "dragging up 30 px raises step 6 by 5 semitones");
        check (processor.getSequencerStep (5).on == step5.on, "a drag does not toggle the step");

        const int noteAfter = processor.getSequencerStep (5).note;
        mouse.wheel (*grid, cell (5), 1.0f);
        check (processor.getSequencerStep (5).note == noteAfter + 1, "the wheel raises the note by a semitone");

        const int velocity = processor.getSequencerStep (7).velocity;
        mouse.down (*grid, cell (7), juce::ModifierKeys::leftButtonModifier | juce::ModifierKeys::shiftModifier);
        mouse.drag (*grid, cell (7).translated (0.0f, 10.0f), juce::ModifierKeys::leftButtonModifier | juce::ModifierKeys::shiftModifier);
        mouse.up (*grid, cell (7).translated (0.0f, 10.0f), true);
        check (processor.getSequencerStep (7).velocity == juce::jlimit (1, 127, velocity - 10), "shift-dragging down 10 px lowers the velocity by 10");

        // v1.11.0: the pattern row and the grid's new gestures.
        const float w = (float) grid->getWidth() / (float) StepSequencer::numSteps;
        const float h = (float) grid->getHeight();
        const auto at = [w] (int step, float x, float y) { return juce::Point<float> (w * (float) step + x * w, y); };

        const int vel9 = processor.getSequencerStep (9).velocity;
        mouse.down (*grid, at (9, 0.5f, h - 20.0f));
        mouse.drag (*grid, at (9, 0.5f, h - 32.0f));
        mouse.up (*grid, at (9, 0.5f, h - 32.0f), true);
        check (processor.getSequencerStep (9).velocity == juce::jlimit (1, 127, vel9 + 12), "dragging the velocity bar up 12 px raises the velocity by 12 (no shift)");

        const auto step10 = processor.getSequencerStep (10);
        mouse.click (*grid, at (10, 0.3f, h - 5.0f));
        check (processor.getSequencerStep (10).tie && processor.getSequencerStep (10).on == step10.on, "TIE marker toggles the tie only");
        mouse.click (*grid, at (10, 0.7f, h - 5.0f));
        check (processor.getSequencerStep (10).slide, "SLD marker toggles the slide");

        auto* undo = dynamic_cast<juce::Button*> (find (ed, "seqUndo"));
        if (undo != nullptr) undo->triggerClick();
        pump();
        check (processor.getSequencerStep (10).tie && ! processor.getSequencerStep (10).slide, "UNDO takes the slide back");
        ed.keyPressed (juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0));
        check (! processor.getSequencerStep (10).tie, "Ctrl+Z takes the tie back");

        set (processor, "seqLength", 4.0f);
        pump (100);
        check (dynamic_cast<StepGrid*> (grid)->getLength() == 4, "the grid follows LENGTH");
        set (processor, "seqLength", 16.0f);

        set (processor, "seqScale", 1.0f);   // C major
        processor.setSequencerStep (11, { true, 60, 100 });
        pump (100);
        mouse.down (*grid, at (11, 0.5f, h * 0.5f));
        mouse.drag (*grid, at (11, 0.5f, h * 0.5f - 12.0f));
        mouse.up (*grid, at (11, 0.5f, h * 0.5f - 12.0f), true);
        check (processor.getSequencerStep (11).note == 64, "with C major locked, dragging up 12 px moves two scale notes (C to E)");

        if (auto* tools = find (ed, "seqTools"))
            if (auto* row = dynamic_cast<PatternRow*> (tools->getParentComponent()))
            {
                const auto before = processor.getSequencerStep (0);
                row->applyTool (PatternRow::Tool::shiftRight);
                check (processor.getSequencerStep (1) == before, "TOOLS shift right moves step 1 to step 2");
                row->undo();
                check (processor.getSequencerStep (0) == before, "and undo moves it back");

                // v1.13.0: choosing a scale fills the steps with it; a host or session changing it does not.
                set (processor, "seqScale", 0.0f);
                processor.setSequencerStep (2, { true, 61, 100 });   // C#4: not in C major
                set (processor, "seqScale", 1.0f);                   // as a host would: no pick in the menu
                pump (100);
                check (processor.getSequencerStep (2).note == 61, "a scale set by the host or a session leaves the steps alone");
                row->fillPatternWithScale();                         // what the user's pick in the menu does
                check (processor.getSequencerStep (0).note == 48 && processor.getSequencerStep (2).note == 52
                           && processor.getSequencerStep (7).note == 60 && processor.getSequencerStep (15).note == 74,
                       "choosing C major fills the steps C3 D3 E3 .. C4 .. D5");
                row->undo();
                check (processor.getSequencerStep (2).note == 61, "and UNDO puts it back");   // C major stays on for ENTER below
            }

        auto* enter = dynamic_cast<juce::Button*> (find (ed, "seqEnter"));
        if (enter != nullptr)
        {
            enter->triggerClick();
            pump();
            const auto step2 = processor.getSequencerStep (2);
            mouse.click (*grid, at (2, 0.5f, h * 0.5f));
            check (processor.getSequencerStep (2).on == step2.on, "while ENTER is armed a click picks the step instead of toggling it");
            juce::AudioBuffer<float> buffer (2, 512);
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::noteOn (1, 61, (juce::uint8) 77), 0);   // C#, snapped to C
            midi.addEvent (juce::MidiMessage::noteOn (1, 67, (juce::uint8) 99), 10);
            processor.processBlock (buffer, midi);
            pump (150);
            check (processor.getSequencerStep (2).note == 60 && processor.getSequencerStep (2).velocity == 77 && processor.getSequencerStep (2).on
                   && processor.getSequencerStep (3).note == 67, "ENTER writes each played note (snapped) and moves on");
            enter->triggerClick();
            pump();
            check (! enter->getToggleState(), "ENTER off");
        }
        set (processor, "seqScale", 0.0f);
    }
    else check (false, "step grid found");

    //==========================================================================
    std::printf ("\nCHOP strip (Oscillator)\n");
    set (processor, "source", 0.0f);
    set (processor, "chopComb", 1.0f);
    if (auto* shape = find (ed, "shapeView"))
    {
        const auto at = [shape] (int step)
        {
            const auto inner = shape->getLocalBounds().toFloat().reduced (4.0f, 3.0f);
            return juce::Point<float> (inner.getX() + inner.getWidth() * ((float) step + 0.5f) / 16.0f, inner.getCentreY());
        };
        const auto bit = [&processor] (int step) { return ((processor.getChopPattern() >> step) & 1u) != 0; };

        const bool before = bit (5);
        mouse.click (*shape, at (5));
        check (bit (5) != before, "click toggles step 6");
        mouse.click (*shape, at (5));
        check (bit (5) == before, "a second click toggles it back");

        // v1.13.0: a drag draws depths, each step taking the pointer's height (top = 15, bottom = 0).
        const auto inner = shape->getLocalBounds().toFloat().reduced (4.0f, 3.0f);
        const auto atHeight = [inner] (int step, float height)   // height 0..1 from the bottom
        {
            return juce::Point<float> (inner.getX() + inner.getWidth() * ((float) step + 0.5f) / 16.0f,
                                       inner.getBottom() - height * inner.getHeight());
        };
        const auto depth = [&processor] (int step) { return ChopSettings::depthOf (processor.getChopDepths(), step); };
        mouse.down (*shape, atHeight (8, 0.0f));
        mouse.drag (*shape, atHeight (8, 0.0f));   // no movement: still a click
        check (depth (8) == 0 || depth (8) == ChopSettings::maxDepth, "a press without moving only toggles the step");
        const float heights[] = { 0.0f, 1.0f / 3.0f, 2.0f / 3.0f, 1.0f };
        for (int s = 8; s <= 11; ++s)
            mouse.drag (*shape, atHeight (s, heights[s - 8]));
        mouse.up (*shape, atHeight (11, 1.0f), true);
        check (depth (8) == 0 && depth (9) == 5 && depth (10) == 10 && depth (11) == 15,
               "a drag from step 9 to 12, rising from the bottom to the top, sets depths 0, 5, 10 and 15");

        mouse.down (*shape, atHeight (0, 1.0f));
        mouse.drag (*shape, atHeight (0, 1.0f) + juce::Point<float> (0.0f, 8.0f));
        mouse.drag (*shape, atHeight (4, 0.5f));   // a fast drag: steps 2 to 4 are filled in too
        mouse.up (*shape, atHeight (4, 0.5f), true);
        check (depth (1) == 8 && depth (2) == 8 && depth (3) == 8 && depth (4) == 8, "a fast drag sets the steps it skipped");

        shape->mouseDoubleClick (mouse.event (*shape, atHeight (5, 0.5f), {}, false));
        check (processor.getChopDepths() == ChopSettings::defaultDepths, "a double-click goes back to every second step");
    }
    else check (false, "shape view found");

    //==========================================================================
    std::printf ("\nSample view\n");
    set (processor, "source", 1.0f);
    set (processor, "smpLoop", 1.0f);   // Loop: the brackets are shown
    if (auto* view = find (ed, "sampleView"))
    {
        const auto inner = view->getLocalBounds().toFloat().reduced (4.0f, 3.0f);
        const auto at = [inner] (float fraction) { return juce::Point<float> (inner.getX() + inner.getWidth() * fraction, inner.getCentreY()); };

        set (processor, "smpLoopStart", 0.2f);
        set (processor, "smpLoopEnd", 1.0f);
        gestures.clear();
        mouse.click (*view, at (0.5f));
        check (std::abs (valueOf (processor, "smpStart") - 0.5f) < 0.01f && gestures.oneGesture (indexOf (processor, "smpStart")),
               "click away from the brackets sets START there, in one gesture");

        gestures.clear();
        mouse.down (*view, at (1.0f));
        mouse.drag (*view, at (0.9f));
        mouse.drag (*view, at (0.8f));
        mouse.up (*view, at (0.8f), true);
        check (std::abs (valueOf (processor, "smpLoopEnd") - 0.8f) < 0.01f && gestures.oneGesture (indexOf (processor, "smpLoopEnd")),
               "dragging the L.END bracket from 100% to 80% moves it, in one gesture");

        mouse.down (*view, at (0.2f));
        mouse.drag (*view, at (0.3f));
        mouse.up (*view, at (0.3f), true);
        check (std::abs (valueOf (processor, "smpLoopStart") - 0.3f) < 0.01f, "dragging the L.START bracket moves it");

        set (processor, "source", 2.0f);
        gestures.clear();
        mouse.down (*view, at (0.1f));
        mouse.drag (*view, at (0.7f));
        mouse.up (*view, at (0.7f), true);
        check (std::abs (valueOf (processor, "grPos") - 0.7f) < 0.01f && gestures.oneGesture (indexOf (processor, "grPos")),
               "Granular: a drag moves POS, in one gesture");

        // L.END is at 80% and not drawn in Granular: a drag that starts on it is still a POS drag.
        mouse.down (*view, at (0.8f));
        mouse.drag (*view, at (0.6f));
        mouse.up (*view, at (0.6f), true);
        check (std::abs (valueOf (processor, "grPos") - 0.6f) < 0.01f && std::abs (valueOf (processor, "smpLoopEnd") - 0.8f) < 0.01f,
               "Granular: a drag that starts on the hidden L.END bracket moves POS and leaves L.END alone");
    }
    else check (false, "sample view found");

    //==========================================================================
    std::printf ("\nSample loading and replaced samples\n");
    {
        const auto wav = writeTestWav (20.0);
        set (processor, "seqOn", 0.0f);
        set (processor, "source", 1.0f);

        // A sample replaced while notes still play it is kept until they end, then freed
        // by the editor's timer (nothing else runs once the notes have stopped).
        const float releaseBefore = valueOf (processor, "release");
        set (processor, "release", 0.05f);   // earlier sections left it wherever their gestures ended
        juce::String error;
        check (processor.loadSampleFile (wav, error), "the test file loads");
        play (processor, true);
        processor.useDefaultSample();
        check (processor.getNumRetiredSamples() == 1, "a sample replaced while notes play it is kept for them");
        for (int i = 0; i < 8; ++i)
            play (processor, false);   // released: the voices fade out and let go of it
        pump (150);
        check (processor.getNumRetiredSamples() == 0, "once those notes have ended, the replaced sample is freed");
        set (processor, "release", releaseBefore);

        // A background load overtaken by PAD must not leave the status on "loading...".
        processor.loadSampleFileAsync (wav);
        processor.useDefaultSample();
        for (int i = 0; i < 100 && processor.getSampleStatus().loading; ++i)
            pump (50);
        check (! processor.getSampleStatus().loading, "a load overtaken by PAD does not leave the status on loading...");
        check (processor.getSampleStatus().name == "Default pad", "and the built-in pad is what plays");

        // The same for two loads in a row: the status clears when the second one is in.
        gestures.changesOnMessageThread = gestures.changesElsewhere = 0;
        processor.loadSampleFileAsync (wav);
        processor.loadSampleFileAsync (wav);
        check (processor.getSampleStatus().loading, "while a file loads in the background the status says so");
        for (int i = 0; i < 100 && processor.getSampleStatus().loading; ++i)
            pump (50);
        check (! processor.getSampleStatus().loading && processor.getSampleStatus().name == wav.getFileName(),
               "two loads in a row end with the file loaded and the status clear");
        pump (100);
        check (gestures.changesOnMessageThread >= 1 && gestures.changesElsewhere == 0,
               "the host hears of a background load on the message thread, never the loader's ("
                   + juce::String (gestures.changesOnMessageThread) + " / " + juce::String (gestures.changesElsewhere) + ")");

        processor.useDefaultSample();
        wav.deleteFile();
    }

    //==========================================================================
    std::printf ("\nEnvelope view: the four points\n");
    if (auto* adsr = dynamic_cast<AdsrView*> (find (ed, "adsrView")))
    {
        struct Point { int handle; const char* id; };
        for (const auto& point : { Point { AdsrView::attackHandle, "attack" }, Point { AdsrView::decayHandle, "decay" },
                                   Point { AdsrView::releaseHandle, "release" } })
        {
            const float before = valueOf (processor, point.id);
            auto at = adsr->handlePosition (point.handle);
            gestures.clear();
            mouse.down (*adsr, at);
            mouse.drag (*adsr, at.translated (40.0f, 0.0f));
            mouse.drag (*adsr, at.translated (80.0f, 0.0f));
            mouse.up (*adsr, at.translated (80.0f, 0.0f), true);
            pump();
            const float longer = valueOf (processor, point.id);
            check (longer > before && gestures.oneGesture (indexOf (processor, point.id)),
                   juce::String (point.id) + ": dragging its point right lengthens it (" + juce::String (before, 3) + " -> " + juce::String (longer, 3) + " s), in one gesture");

            at = adsr->handlePosition (point.handle);
            mouse.down (*adsr, at);
            mouse.drag (*adsr, at.translated (-50.0f, 0.0f));
            mouse.up (*adsr, at.translated (-50.0f, 0.0f), true);
            pump();
            check (valueOf (processor, point.id) < longer, juce::String (point.id) + ": dragging it left shortens it");

            at = adsr->handlePosition (point.handle);
            gestures.clear();
            adsr->mouseDoubleClick (mouse.event (*adsr, at, juce::ModifierKeys::leftButtonModifier, false));
            pump();
            auto* param = parameter (processor, point.id);
            check (std::abs (param->getValue() - param->getDefaultValue()) < 1.0e-6f && gestures.oneGesture (indexOf (processor, point.id)),
                   juce::String (point.id) + ": a double-click puts it back to its default, in one gesture");
            set (processor, point.id, before);
        }

        // Sustain follows the pointer's height: a quarter of the way down the plot is 75%.
        {
            const float before = valueOf (processor, "sustain");
            const auto at = adsr->handlePosition (AdsrView::sustainHandle);
            const float top = adsr->handlePosition (AdsrView::attackHandle).y, bottom = adsr->handlePosition (AdsrView::releaseHandle).y;
            const juce::Point<float> target (at.x, top + 0.25f * (bottom - top));
            gestures.clear();
            mouse.down (*adsr, at);
            mouse.drag (*adsr, target);
            mouse.up (*adsr, target, true);
            pump();
            check (std::abs (valueOf (processor, "sustain") - 0.75f) < 0.011f && gestures.oneGesture (indexOf (processor, "sustain")),
                   "sustain: dragging its point to a quarter of the way down sets " + juce::String (valueOf (processor, "sustain"), 2) + ", in one gesture");
            set (processor, "sustain", before);
        }

        // A press away from every point does nothing.
        {
            const float a = valueOf (processor, "attack"), d = valueOf (processor, "decay"), s = valueOf (processor, "sustain"), r = valueOf (processor, "release");
            const auto empty = adsr->handlePosition (AdsrView::releaseHandle).translated (-30.0f, -60.0f);
            gestures.clear();
            mouse.down (*adsr, empty);
            mouse.drag (*adsr, empty.translated (40.0f, 20.0f));
            mouse.up (*adsr, empty.translated (40.0f, 20.0f), true);
            pump();
            check (valueOf (processor, "attack") == a && valueOf (processor, "decay") == d && valueOf (processor, "sustain") == s
                       && valueOf (processor, "release") == r && gestures.begins.empty(),
                   "a drag that starts away from the points changes nothing");
        }
    }
    else check (false, "envelope view found");

    //==========================================================================
    std::printf ("\nEnvelope tabs: AMP and FILTER\n");
    {
        check (allShowing (ed, ampEnvControls, std::size (ampEnvControls), true)
                   && allShowing (ed, filterEnvControls, std::size (filterEnvControls), false),
               "AMP (the default) shows the amp envelope's view and knobs, and not the filter envelope's");
        showEnvTab (ed, 1);
        check (allShowing (ed, filterEnvControls, std::size (filterEnvControls), true)
                   && allShowing (ed, ampEnvControls, std::size (ampEnvControls), false),
               "FILTER shows the filter envelope's view and knobs and hides the amp envelope's");
        showEnvTab (ed, 0);
        check (allShowing (ed, ampEnvControls, std::size (ampEnvControls), true)
                   && allShowing (ed, filterEnvControls, std::size (filterEnvControls), false),
               "AMP shows the amp envelope again");

        // Each filter-envelope knob and point moves its own parameter and nothing else, in one gesture.
        showEnvTab (ed, 1);
        const auto values = [&processor]
        {
            std::vector<float> v;
            for (auto* param : processor.getParameters())
                v.push_back (param->getValue());
            return v;
        };
        const auto onlyChanged = [&] (const std::vector<float>& before, int index)
        {
            const auto after = values();
            for (size_t i = 0; i < after.size(); ++i)
                if ((after[i] != before[i]) != ((int) i == index))
                    return false;
            return gestures.oneGesture (index) && gestures.begins.size() == 1;
        };
        for (const auto* id : { "filterAttack", "filterDecay", "filterSustain", "filterRelease" })
        {
            auto* knob = dynamic_cast<juce::Slider*> (find (ed, id));
            if (knob == nullptr) { check (false, juce::String (id) + " is a knob"); continue; }
            const float start = valueOf (processor, id);

            // A rotary knob follows the pointer's angle round its centre: from 12 o'clock to 3 o'clock.
            const auto centre = knob->getLocalBounds().getCentre().toFloat();
            auto before = values();
            gestures.clear();
            mouse.down (*knob, centre.translated (0.0f, -18.0f));
            mouse.drag (*knob, centre.translated (12.0f, -12.0f));
            mouse.drag (*knob, centre.translated (18.0f, 0.0f));
            mouse.up (*knob, centre.translated (18.0f, 0.0f), true);
            pump();
            check (onlyChanged (before, indexOf (processor, id)),
                   juce::String (id) + ": dragging the knob moves it (" + juce::String (start, 3) + " -> "
                       + juce::String (valueOf (processor, id), 3) + ") and nothing else, in one gesture");

            before = values();
            gestures.clear();
            mouse.wheel (*knob, centre, -0.25f);
            pump();
            check (onlyChanged (before, indexOf (processor, id)), juce::String (id) + ": the wheel moves it and nothing else, in one gesture");
            set (processor, id, start);
        }

        if (auto* view = dynamic_cast<AdsrView*> (find (ed, "filterAdsrView")))
        {
            const float start = valueOf (processor, "filterDecay");
            const auto at = view->handlePosition (AdsrView::decayHandle);
            const auto before = values();
            gestures.clear();
            mouse.down (*view, at);
            mouse.drag (*view, at.translated (40.0f, 0.0f));
            mouse.up (*view, at.translated (40.0f, 0.0f), true);
            pump();
            check (valueOf (processor, "filterDecay") > start && onlyChanged (before, indexOf (processor, "filterDecay")),
                   "the filter envelope's D point lengthens Filter Decay and nothing else, in one gesture");

            gestures.clear();
            view->mouseDoubleClick (mouse.event (*view, view->handlePosition (AdsrView::decayHandle), juce::ModifierKeys::leftButtonModifier, false));
            pump();
            auto* param = parameter (processor, "filterDecay");
            check (std::abs (param->getValue() - param->getDefaultValue()) < 1.0e-6f && gestures.oneGesture (indexOf (processor, "filterDecay")),
                   "a double-click on it puts Filter Decay back to its default, in one gesture");
            set (processor, "filterDecay", start);
        }
        else check (false, "filter envelope view found");
        showEnvTab (ed, 0);
    }

    return finish();
}
