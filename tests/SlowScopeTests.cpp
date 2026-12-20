// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    v1.18.2 SLOW, the scope's slow motion (layout-spec.md part 2).

    The model alone (gui/SlowScopeModel.h, its own clock):
      - the first cycle shows at once; running, a new sweep latches the newest cycle every 1 / RATE s
        and the one it replaces becomes "before"; the beam crosses 0..1 over a sweep;
      - paused, the beam parks at the right, cycles that arrive change nothing, and STEP (only while
        paused) latches the next one pushed after it, the shown one becoming "before";
      - PIN keeps its cycle across sweeps and STEPs, and is the ghost while on ("before" otherwise);
      - no cycle for 0.5 s: no note; RATE is kept within 1..20; NaN bins are filled round the cycle.
    Through the editor:
      - slowView / slowRate are saved in the state (not parameters) and restored by a new editor;
      - the tap is wanted with SLOW on even while the SHAPE strip is hidden (two wishes ORed), and
        not on another view; the editor reads the tap once a tick and both SHAPE and SLOW get it;
      - the audio is bit-identical with SLOW on and off;
      - [SLOW] shows on the SCOPE view; with SLOW on the bar's parts lie inside the trace area and
        do not overlap; STEP is enabled only while paused; Sample and Granular show their state.

    Build with CMake:  cmake -B build -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target SlowScopeTests
    Run the resulting SlowScopeTests executable (an X display on Linux); it exits non-zero on failure.
*/
#include "plugin/NeonSynthProcessor.h"
#include "gui/NeonSynthEditor.h"
#include "gui/SlowScopeModel.h"
#include "EditorTestHelpers.h"
#include <cmath>
#include <cstring>
#include <limits>
#include <vector>

using namespace editortest;

namespace
{
    using Frame = HeardCycle::Frame;

    Frame frameOf (float level, std::uint32_t serial)
    {
        Frame f;
        for (size_t k = 0; k < f.values.size(); ++k)
            f.values[k] = level * std::sin (juce::MathConstants<float>::twoPi * ((float) k + 0.5f) / (float) HeardCycle::numBins);
        f.serial = serial;
        return f;
    }

    std::uint32_t serialOf (const Frame* f)   { return f != nullptr ? f->serial : 0u; }

    //==========================================================================
    void testModel()
    {
        std::printf ("The model alone\n");
        SlowScopeModel m;
        check (m.getRate() == 4 && m.current() == nullptr && m.ghost() == nullptr, "fresh: 4 Hz, nothing shown");
        m.setRate (0);
        check (m.getRate() == 1, "RATE floors at 1 Hz");
        m.setRate (99);
        check (m.getRate() == 20, "RATE tops at 20 Hz");
        m.setRate (4);   // a sweep every 250 ms

        double t = 1000.0;
        m.push (frameOf (0.5f, 1), t);
        check (serialOf (m.current()) == 1 && m.before() == nullptr, "the first cycle shows at once");
        m.advance (t);
        check (m.beamPosition() == 0.0f, "the beam starts at the left");
        m.push (frameOf (0.6f, 2), t + 50.0);
        m.advance (t + 125.0);
        check (std::abs (m.beamPosition() - 0.5f) < 1.0e-4f && serialOf (m.current()) == 1,
               "half a sweep: beam in the middle, the latched cycle kept (newer ones wait)");
        m.push (frameOf (0.7f, 3), t + 200.0);
        check (m.advance (t + 250.0) && serialOf (m.current()) == 3 && serialOf (m.before()) == 1,
               "a sweep later the newest cycle is latched and the last becomes 'before'");
        check (m.beamPosition() == 0.0f && serialOf (m.ghost()) == 1, "the beam starts again; the ghost is 'before'");
        m.advance (t + 500.0);
        check (serialOf (m.current()) == 3 && serialOf (m.before()) == 3, "nothing new: the two sweeps coincide");
        const int latches = m.getLatchCount();
        m.advance (t + 5000.0);
        m.advance (t + 5010.0);
        check (m.getLatchCount() == latches + 1, "a stalled clock starts afresh rather than catching up");

        // Pause and STEP.
        t = 10000.0;
        check (! m.step() && ! m.isStepPending(), "STEP does nothing while running");
        m.setPaused (true, t);
        m.advance (t);
        check (m.beamPosition() == 1.0f, "paused: the beam parks at the right end");
        m.push (frameOf (0.2f, 4), t + 10.0);
        m.advance (t + 1000.0);
        check (serialOf (m.current()) == 3, "paused: new cycles change nothing (knob turns wait for STEP)");
        check (m.step() && m.isStepPending(), "STEP while paused waits for the next cycle");
        check (serialOf (m.current()) == 3, "the cycle already read is not taken: STEP wants the next one played");
        m.push (frameOf (0.3f, 5), t + 1020.0);
        check (serialOf (m.current()) == 5 && serialOf (m.before()) == 3 && ! m.isStepPending(),
               "the next cycle is latched; the one shown before it becomes 'before'");
        m.push (frameOf (0.35f, 6), t + 1040.0);
        check (serialOf (m.current()) == 5, "one STEP, one cycle");

        // PIN.
        m.setPinned (true);
        check (serialOf (m.pinnedCycle()) == 5 && serialOf (m.ghost()) == 5, "PIN keeps the shown cycle; it is the ghost");
        m.step();
        m.push (frameOf (0.4f, 7), t + 1100.0);
        m.step();
        m.push (frameOf (0.45f, 8), t + 1150.0);
        check (serialOf (m.current()) == 8 && serialOf (m.pinnedCycle()) == 5 && serialOf (m.ghost()) == 5,
               "PIN keeps its cycle across STEPs; 'before' is not the ghost while pinned");
        m.setPaused (false, t + 1200.0);
        m.push (frameOf (0.5f, 9), t + 1300.0);
        m.advance (t + 1450.0);
        check (serialOf (m.current()) == 9 && serialOf (m.ghost()) == 5, "and across running sweeps");
        m.setPinned (false);
        check (m.pinnedCycle() == nullptr && serialOf (m.ghost()) == 8, "unpinned: the ghost is 'before' again");

        // No note.
        check (m.hasNote (t + 1700.0) && ! m.hasNote (t + 1801.0), "no cycle for 0.5 s: no note");

        m.reset();
        check (m.current() == nullptr && ! m.isPaused() && ! m.isPinned() && m.getRate() == 4,
               "reset forgets the cycles, PAUSE and PIN, keeps RATE");

        // PIN before any cycle pins the first one.
        m.setPinned (true);
        m.push (frameOf (0.5f, 20), 0.0);
        check (serialOf (m.pinnedCycle()) == 20, "PIN with nothing shown pins the first cycle");

        // Empty bins.
        Frame sparse;
        sparse.values.fill (std::numeric_limits<float>::quiet_NaN());
        std::array<float, HeardCycle::numBins> v {};
        check (! SlowScopeModel::filledValues (sparse, v), "a frame with no samples draws nothing");
        sparse.values[10] = 1.0f;
        sparse.values[20] = -1.0f;
        const bool filled = SlowScopeModel::filledValues (sparse, v);
        check (filled && std::abs (v[15]) < 1.0e-6f && v[0] > -1.0f && v[0] < 1.0f && std::isfinite (v[200]),
               "NaN bins are filled from their neighbours, round the cycle");
        check (SlowScopeModel::peakOf (sparse) == 1.0f, "the peak ignores empty bins");
    }

    //==========================================================================
    std::vector<float> renderNote (NeonSynthProcessor& p, int blocks)
    {
        constexpr int blockSize = 256;
        juce::AudioBuffer<float> buffer (2, blockSize);
        std::vector<float> out;
        for (int b = 0; b < blocks; ++b)
        {
            juce::MidiBuffer midi;
            if (b == 0)
                midi.addEvent (juce::MidiMessage::noteOn (1, 45, (juce::uint8) 110), 0);
            buffer.clear();
            p.processBlock (buffer, midi);
            for (int ch = 0; ch < 2; ++ch)
                out.insert (out.end(), buffer.getReadPointer (ch), buffer.getReadPointer (ch) + blockSize);
        }
        return out;
    }

    void testAudioUnchanged()
    {
        std::printf ("\nAudio with SLOW on and off\n");
        std::vector<float> renders[2];
        for (int slowOn = 0; slowOn < 2; ++slowOn)
        {
            NeonSynthProcessor p;
            set (p, "cutoff", 900.0f);
            set (p, "filterRes", 60.0f);
            p.setRateAndBufferSizeDetails (48000.0, 256);
            p.prepareToPlay (48000.0, 256);
            std::unique_ptr<juce::AudioProcessorEditor> editor;
            if (slowOn == 1)   // the editor with SLOW on, against no editor and no tap at all
            {
                editor.reset (p.createEditorAndMakeActive());
                if (auto* scope = dynamic_cast<OscilloscopeView*> (find (*editor, "scopeView")))
                    scope->getSlow().setSlow (true);
                pump();
            }
            check (p.isHeardCycleWanted() == (slowOn == 1), slowOn == 1 ? "SLOW on: the tap runs" : "no editor: no tap");
            renders[slowOn] = renderNote (p, 120);
            if (editor != nullptr)
            {
                p.editorBeingDeleted (editor.get());
                editor.reset();
            }
            p.releaseResources();
        }
        check (renders[0].size() == renders[1].size()
                   && std::memcmp (renders[0].data(), renders[1].data(), renders[0].size() * sizeof (float)) == 0,
               "the output is bit-identical with SLOW on (tapping) and off");
    }

    //==========================================================================
    bool inside (juce::Rectangle<int> outer, juce::Rectangle<int> r)   { return outer.contains (r); }

    juce::Rectangle<int> designBoundsOf (juce::Component& c, juce::Component& scope)
    {
        return c.getBounds().translated (scope.getX(), scope.getY());   // the scope's parent is on the design grid
    }

    void testEditor()
    {
        std::printf ("\nIn the editor\n");
        NeonSynthProcessor processor;
        processor.setRateAndBufferSizeDetails (48000.0, 256);
        processor.prepareToPlay (48000.0, 256);
        std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditorAndMakeActive());
        auto* ed = dynamic_cast<NeonSynthEditor*> (editor.get());
        auto* scope = ed != nullptr ? dynamic_cast<OscilloscopeView*> (find (*ed, "scopeView")) : nullptr;
        check (scope != nullptr, "the editor and its scope");
        if (scope == nullptr)
            return;
        auto& slow = scope->getSlow();
        pump();

        check (showing (slow.getSlowButton(), *ed) && ! slow.isSlow(), "[SLOW] shows on the SCOPE view, off");
        check (slow.getSlowButton().getComponentID().isEmpty() && slow.getComponentID().isEmpty(),
               "SLOW's parts carry no component IDs");
        check (designBoundsOf (slow.getSlowButton(), *scope) == juce::Rectangle<int> (872, 300, 52, 22), "[SLOW] at (872, 300, 52, 22)");
        check (! slow.getPauseButton().isVisible() && ! slow.getRateSlider().isVisible(), "the bar is hidden while SLOW is off");
        check (! processor.getAPVTS().state.hasProperty (NeonSynthEditor::slowViewPropertyId)
                   || ! (bool) processor.getAPVTS().state.getProperty (NeonSynthEditor::slowViewPropertyId),
               "SLOW is off by default");

        // The tap's two wishes.
        set (processor, "source", 1.0f);   // Sample: the SHAPE strip hidden
        check (! processor.isHeardCycleWanted(), "SHAPE hidden, SLOW off: no tap");
        slow.getSlowButton().triggerClick();
        pump();
        check (slow.isSlow() && (bool) processor.getAPVTS().state.getProperty (NeonSynthEditor::slowViewPropertyId),
               "clicking [SLOW] turns it on and saves slowView");
        check (processor.isHeardCycleWanted(), "SLOW on: the tap runs with the SHAPE strip hidden");
        if (auto* spectrumButton = dynamic_cast<juce::Button*> (find (*ed, "spectrumButton")))
        {
            spectrumButton->triggerClick();
            pump();
            check (! processor.isHeardCycleWanted() && ! showing (slow, *ed), "another view: SLOW hidden, the tap off");
            check (ed->getCodePanel().getBottomEdge() == CodePanel::defaultBottom, "and the code panel back at 332");
        }
        if (auto* scopeButton = dynamic_cast<juce::Button*> (find (*ed, "scopeButton")))
        {
            scopeButton->triggerClick();
            pump();
        }
        check (processor.isHeardCycleWanted() && ed->getCodePanel().getBottomEdge() == CodePanel::slowBottom,
               "back on SCOPE: the tap runs, the code panel at 296");
        check (slow.getShown() == SlowScope::Shown::noCycleSource || slow.getShown() == SlowScope::Shown::noNote, "Sample: no cycle to show");
        set (processor, "source", 0.0f);

        // Layout with SLOW on: every part inside the trace area, none overlapping another.
        const juce::Rectangle<int> traceArea (452, 136, 476, 188);
        juce::Component* parts[] = { &slow.getPauseButton(), &slow.getStepButton(), &slow.getPinButton(),
                                     &slow.getRateSlider(), &slow.getSlowButton() };
        bool allInside = true, noOverlap = true, everyPartShowing = true;
        for (size_t i = 0; i < std::size (parts); ++i)
        {
            const auto r = designBoundsOf (*parts[i], *scope);
            allInside = allInside && inside (traceArea, r);
            everyPartShowing = everyPartShowing && showing (*parts[i], *ed);
            for (size_t j = i + 1; j < std::size (parts); ++j)
                noOverlap = noOverlap && ! r.intersects (designBoundsOf (*parts[j], *scope));
        }
        check (everyPartShowing, "SLOW on: PAUSE, STEP, PIN, RATE and SLOW show");
        check (allInside, "all inside the trace area (452, 136, 476, 188)");
        check (noOverlap, "none overlaps another");
        check (designBoundsOf (slow.getPauseButton(), *scope) == SlowScope::Design::pause
                   && designBoundsOf (slow.getRateSlider(), *scope) == SlowScope::Design::rate,
               "at the spec's rects");

        // STEP only while paused; the controls; no note yet.
        check (slow.getShown() == SlowScope::Shown::noNote, "no note yet: the no-note state");
        check (! slow.getStepButton().isEnabled(), "STEP disabled while running");
        slow.getPauseButton().triggerClick();
        pump();
        check (slow.getModel().isPaused() && slow.getStepButton().isEnabled(), "PAUSE: STEP enabled");
        slow.getPauseButton().triggerClick();
        pump();
        check (! slow.getStepButton().isEnabled(), "running again: STEP disabled");

        // RATE is saved.
        slow.getRateSlider().setValue (12.0, juce::sendNotificationSync);
        check (slow.getRate() == 12 && (int) processor.getAPVTS().state.getProperty (NeonSynthEditor::slowRatePropertyId) == 12,
               "RATE 12 Hz, saved as slowRate");

        // One read a tick, for SHAPE and SLOW: play a note and let the editor's timer run.
        juce::AudioBuffer<float> buffer (2, 256);
        for (int frame = 0; frame < 24; ++frame)
        {
            juce::MidiBuffer midi;
            if (frame == 0)
                midi.addEvent (juce::MidiMessage::noteOn (1, 45, (juce::uint8) 110), 0);
            for (int b = 0; b < 6; ++b)
            {
                processor.processBlock (buffer, midi);
                midi.clear();
            }
            pump (34);
        }
        auto* shape = dynamic_cast<ShapeView*> (find (*ed, "shapeView"));
        check (slow.getModel().current() != nullptr && slow.getModel().getLatchCount() > 1,
               "SLOW receives the heard cycles");
        check (shape != nullptr && shape->isHeardShown(), "and the SHAPE strip too (the editor reads once and hands out the frame)");
        check (slow.getShown() == SlowScope::Shown::running && slow.getCaption() == SlowScope::runningCaption, "a note: running");

        // PIN keeps its cycle across STEPs, through the GUI.
        slow.getPauseButton().triggerClick();
        pump();
        slow.getPinButton().triggerClick();
        pump();
        const auto pinnedSerial = serialOf (slow.getModel().pinnedCycle());
        check (pinnedSerial != 0 && slow.getCaption() == SlowScope::pausedCaption, "paused and pinned");
        for (int i = 0; i < 2; ++i)
        {
            slow.getStepButton().triggerClick();
            pump();
            juce::MidiBuffer none;
            for (int b = 0; b < 6; ++b)
                processor.processBlock (buffer, none);
            pump (40);
        }
        check (serialOf (slow.getModel().pinnedCycle()) == pinnedSerial && serialOf (slow.getModel().current()) > pinnedSerial,
               "two STEPs: new cycles shown, the pinned one kept");

        // Sample and Granular have no single cycle.
        set (processor, "source", 1.0f);
        pump (80);
        check (slow.getShown() == SlowScope::Shown::noCycleSource && slow.getCaption() == SlowScope::noCycleCaption,
               "Sample: SLOW says it has no single cycle");
        set (processor, "source", 0.0f);

        // The view setting survives the editor (PAUSE and PIN do not).
        processor.editorBeingDeleted (editor.get());
        editor.reset();
        juce::MemoryBlock saved;
        processor.getStateInformation (saved);
        NeonSynthProcessor restored;
        restored.setStateInformation (saved.getData(), (int) saved.getSize());
        std::unique_ptr<juce::AudioProcessorEditor> again (restored.createEditorAndMakeActive());
        pump();
        auto* scopeAgain = dynamic_cast<OscilloscopeView*> (find (*again, "scopeView"));
        check (scopeAgain != nullptr && scopeAgain->getSlow().isSlow() && scopeAgain->getSlow().getRate() == 12
                   && ! scopeAgain->getSlow().getModel().isPaused() && ! scopeAgain->getSlow().getModel().isPinned(),
               "a saved session reopens with SLOW on at 12 Hz, running, unpinned");
        check (restored.isHeardCycleWanted(), "and the tap wanted");
        bool isParameter = false;
        for (auto* parameter : restored.getParameters())
            if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (parameter))
                isParameter = isParameter || withId->paramID.startsWith ("slow");
        check (! isParameter, "slowView and slowRate are not parameters");
        restored.editorBeingDeleted (again.get());
        again.reset();
        check (! restored.isHeardCycleWanted(), "closing the editor drops SLOW's wish");
        processor.releaseResources();
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    testModel();
    testAudioUnchanged();
    testEditor();
    return finish();
}
