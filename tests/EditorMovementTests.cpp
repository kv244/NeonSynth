// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    v1.16.5 "Movement", part of the EditorTests program (compiled into it, in a file of its own so
    EditorTests.cpp stays under 50 KB): the step grid's Alt / Ctrl-drag for a step's chance (the
    gesture, the tag, Alt + wheel, UNDO, the fill), and the LFO FEEDBACK knob on the FEEDBACK page.
*/
#include "EditorTestHelpers.h"

using namespace editortest;

void movementEditorTests (EditorFixture& fixture);

void movementEditorTests (EditorFixture& fixture)
{
    auto& processor = fixture.processor;
    auto& ed = *fixture.editor;

    //==========================================================================
    std::printf ("\nStep probability (v1.16.5): Alt-drag or Ctrl-drag sets a step's chance\n");
    {
        auto* grid = dynamic_cast<StepGrid*> (find (ed, "stepGrid"));
        auto* tools = find (ed, "seqTools");
        auto* row = tools != nullptr ? dynamic_cast<PatternRow*> (tools->getParentComponent()) : nullptr;
        if (grid != nullptr && row != nullptr)
        {
            const float cellWidth = (float) grid->getWidth() / (float) StepSequencer::numSteps;
            const auto centreOf = [&] (int step) { return juce::Point<float> (cellWidth * ((float) step + 0.5f), (float) grid->getHeight() * 0.35f); };
            const auto known = StepSequencer::Step { true, 62, 100 };
            for (int i = 0; i < StepSequencer::numSteps; ++i)
                processor.setSequencerStep (i, known);
            while (row->canUndo())
                row->undo();
            pump();
            const auto left = juce::ModifierKeys::leftButtonModifier;
            const auto alt = juce::ModifierKeys (left | juce::ModifierKeys::altModifier);
            const auto ctrl = juce::ModifierKeys (left | juce::ModifierKeys::commandModifier);   // Ctrl here, Cmd on macOS
            const auto gesture = [&] (int step, float dy, juce::ModifierKeys mods)
            {
                const auto at = centreOf (step);
                fixture.mouse.down (*grid, at, mods);
                fixture.mouse.drag (*grid, at.translated (0.0f, dy * 0.5f), mods);
                fixture.mouse.drag (*grid, at.translated (0.0f, dy), mods);
                const int tag = grid->getChanceTagStep();
                grid->mouseUp (fixture.mouse.event (*grid, at.translated (0.0f, dy), mods, true));
                return tag;
            };

            const int tagWhileDragging = gesture (2, 38.0f, alt);   // 38 px down: 100 -> 62
            auto s = processor.getSequencerStep (2);
            check (s.chance == 62 && s.on && s.note == 62 && s.velocity == 100, "Alt + drag 38 px down: the chance 100% -> 62%, nothing else changes");
            check (tagWhileDragging == 2 && grid->getChanceTagStep() == -1, "the value tag shows on the step while the gesture is held, and goes on release");
            gesture (2, -20.0f, alt);
            check (processor.getSequencerStep (2).chance == 82, "Alt + drag 20 px up: 62% -> 82%");
            gesture (2, -500.0f, alt);
            check (processor.getSequencerStep (2).chance == 100, "the chance stops at 100%");
            gesture (5, 300.0f, ctrl);
            check (processor.getSequencerStep (5).chance == 0 && processor.getSequencerStep (5).note == 62,
                   "Ctrl + drag (Cmd on macOS) does the same, for window managers that take Alt + drag: down to 0%");
            gesture (5, -10.0f, juce::ModifierKeys (alt.getRawFlags() | juce::ModifierKeys::shiftModifier));
            check (processor.getSequencerStep (5).chance == 10 && processor.getSequencerStep (5).velocity == 100, "Alt + Shift is the chance too, not the velocity");

            gesture (7, -12.0f, juce::ModifierKeys::rightButtonModifier);
            s = processor.getSequencerStep (7);
            check (s.velocity == 112 && s.chance == 100, "right-drag is still the velocity, and leaves the chance");

            fixture.mouse.down (*grid, centreOf (9), alt);
            grid->mouseUp (fixture.mouse.event (*grid, centreOf (9), alt, false));
            check (processor.getSequencerStep (9) == known, "Alt + click without a drag does nothing (no toggle)");
            fixture.mouse.click (*grid, centreOf (9));
            check (! processor.getSequencerStep (9).on, "a plain click still toggles the step");
            processor.setSequencerStep (9, known);

            juce::MouseWheelDetails notch {};
            notch.deltaY = -0.25f;
            grid->mouseWheelMove (fixture.mouse.event (*grid, centreOf (11), alt, false), notch);
            grid->mouseWheelMove (fixture.mouse.event (*grid, centreOf (11), alt, false), notch);
            check (processor.getSequencerStep (11).chance == 90 && processor.getSequencerStep (11).note == 62, "Alt + wheel: the chance -5 a notch");

            // UNDO takes back one gesture at a time.
            row->undo();
            check (processor.getSequencerStep (11).chance == 95, "UNDO takes back one Alt + wheel notch");
            row->undo();
            row->undo();
            check (processor.getSequencerStep (11).chance == 100 && processor.getSequencerStep (7).velocity == 100
                       && processor.getSequencerStep (5).chance == 10,
                   "UNDO goes back through the velocity drag, each gesture once");
            row->undo();
            check (processor.getSequencerStep (5).chance == 0, "UNDO takes back the Alt + Shift gesture as one step");

            // The fill drops with the chance; at 100% the cell is drawn as before.
            for (int i = 0; i < StepSequencer::numSteps; ++i)
                processor.setSequencerStep (i, known);
            pump();
            const auto full = grid->createComponentSnapshot (grid->getLocalBounds());
            auto low = known;
            low.chance = 60;
            processor.setSequencerStep (1, low);
            pump();
            const auto lowered = grid->createComponentSnapshot (grid->getLocalBounds());
            const auto brightness = [] (const juce::Image& image, juce::Point<float> at) { const auto c = image.getPixelAt ((int) at.x, (int) at.y); return c.getFloatAlpha() * c.getBrightness(); };
            const juce::Point<float> nearTop (cellWidth * 1.0f + 5.0f, (float) grid->getHeight() * 0.18f);
            const juce::Point<float> nearBottom (cellWidth * 1.0f + 5.0f, (float) grid->getHeight() * 0.50f);
            const juce::Point<float> otherCell (cellWidth * 3.0f + 5.0f, (float) grid->getHeight() * 0.18f);
            std::printf ("        (brightness near the top %.3f -> %.3f, near the bottom %.3f -> %.3f)\n", (double) brightness (full, nearTop),
                         (double) brightness (lowered, nearTop), (double) brightness (full, nearBottom), (double) brightness (lowered, nearBottom));
            check (brightness (lowered, nearTop) < brightness (full, nearTop) && brightness (lowered, nearBottom) > brightness (full, nearBottom)
                       && brightness (lowered, otherCell) == brightness (full, otherCell),
                   "at 60% the step's wash fills only its lower part, a little brighter; the other cells are unchanged");
            processor.setSequencerStep (1, known);
            pump();
            const auto again = grid->createComponentSnapshot (grid->getLocalBounds());
            bool same = true;
            for (int y = 0; y < full.getHeight() && same; ++y)
                for (int x = 0; x < full.getWidth() && same; ++x)
                    same = full.getPixelAt (x, y) == again.getPixelAt (x, y);
            check (same, "back at 100% the grid is drawn exactly as before");
            check (grid->getTooltip().contains ("Alt-drag (or Ctrl-drag)"), "the grid's hint names Alt-drag and Ctrl-drag");
            while (row->canUndo())
                row->undo();
        }
        else check (false, "the step grid and the pattern row found");
    }

    std::printf ("\nLFO FEEDBACK (v1.16.5): the sixth knob on the FEEDBACK page\n");
    {
        auto* lfo = dynamic_cast<juce::Slider*> (find (ed, "lfoFeedback"));
        auto* vel = dynamic_cast<juce::Slider*> (find (ed, "feedbackVel"));
        if (lfo != nullptr && vel != nullptr)
        {
            showPage (ed, 1);
            pump();
            check (showing (*lfo, ed), "LFO shows on the FEEDBACK page");
            check (lfo->getBounds() == juce::Rectangle<int> (1160, 538, 70, 42) - Page::area.getPosition()
                       && lfo->getY() == vel->getY() && lfo->getX() > vel->getRight(),
                   "in the free sixth slot, (1160, 538), beside VEL; nothing moved");
            check (lfo->getMinimum() == -100.0 && lfo->getMaximum() == 100.0 && lfo->getDoubleClickReturnValue() == 0.0
                       && lfo->isDoubleClickReturnEnabled(), "bipolar -100..+100%, double-click returns it to 0");
            check (lfo->getTooltip().contains ("1 + LFO x this") && lfo->getTooltip().contains ("A route at 0 stays off"), "its hint says what it does");
            set (processor, "lfoFeedback", 40.0f);
            pump (100);
            bool readout = false;
            for (auto* child : lfo->getParentComponent()->getChildren())
                if (auto* label = dynamic_cast<juce::Label*> (child); label != nullptr && label->getText() == "+40%"
                        && label->getBounds() == juce::Rectangle<int> (1160, 594, 70, 14) - Page::area.getPosition())
                    readout = true;
            check (readout, "its readout under it says +40%");
            set (processor, "lfoFeedback", 0.0f);
            pump (100);
            showPage (ed, 0);
            pump();
            check (! showing (*lfo, ed), "LFO is hidden on PLAY");
        }
        else check (false, "the LFO and VEL feedback knobs found");
    }
}
