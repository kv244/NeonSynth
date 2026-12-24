// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    gui/Lattice.h (v1.18.4): its window belongs to the Standalone and to nothing else.

      - A plug-in's editor has none and leaves the key to the host.
      - In the Standalone one key opens it and closes it again, Esc closes it, and it takes no other
        key: not a step key's letter alone, nor with Shift or Alt.
      - Everything it draws is there: the data unfolds to its text and pictures.

    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target LatticeTests
    Run the resulting LatticeTests executable; it exits non-zero on failure.
    --write <folder> also saves the window as a PNG at 200%, for review.
    On Linux it needs an X display (in CI: xvfb-run).
*/
#include "EditorTestHelpers.h"
#include "DesktopWindowSupport.h"
#include "gui/Lattice.h"
#include "gui/NeonStyle.h"

using namespace editortest;

namespace
{
    const juce::KeyPress chord (0x52, juce::ModifierKeys::commandModifier, 0);
    const juce::KeyPress escape (juce::KeyPress::escapeKey);

    /** Closes an editor the way a plug-in wrapper does: the processor is told first. */
    struct CloseEditor
    {
        NeonSynthProcessor* processor;
        void operator() (juce::AudioProcessorEditor* editor) const
        {
            processor->editorBeingDeleted (editor);
            delete editor;
        }
    };

    std::unique_ptr<juce::AudioProcessorEditor, CloseEditor> editorOf (NeonSynthProcessor& processor)
    {
        processor.getMidiLearn().setDefaultFile ({});
        return { processor.createEditorAndMakeActive(), CloseEditor { &processor } };
    }

    /** How many pixels of an area are not the window's background. */
    int countDrawn (const juce::Image& image, juce::Rectangle<int> area)
    {
        int drawn = 0;
        for (int y = area.getY(); y < area.getBottom(); ++y)
            for (int x = area.getX(); x < area.getRight(); ++x)
                if (image.getPixelAt (x, y) != neon::background)
                    ++drawn;
        return drawn;
    }
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI gui;
    desktoptest::ignoreXErrorsLikeAJuceApplication();

    std::printf ("A plug-in\n");
    {
        NeonSynthProcessor plugin;
        const auto editor = editorOf (plugin);
        auto* ed = dynamic_cast<NeonSynthEditor*> (editor.get());
        check (ed != nullptr && ed->getLattice() == nullptr, "a plug-in has none");
        check (ed != nullptr && ! ed->keyPressed (chord), "and the host keeps the key");
    }

    std::printf ("\nThe Standalone\n");
    juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Standalone);
    NeonSynthProcessor standalone;
    juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined);
    const auto editor = editorOf (standalone);
    auto* ed = dynamic_cast<NeonSynthEditor*> (editor.get());
    auto* lattice = ed != nullptr ? ed->getLattice() : nullptr;
    check (lattice != nullptr && lattice->getWindow() == nullptr, "nothing is made before it is asked for");
    if (lattice == nullptr)
        return finish();

    for (const auto mods : { 0, (int) juce::ModifierKeys::shiftModifier, (int) juce::ModifierKeys::altModifier,
                             juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier })
        check (! lattice->take (juce::KeyPress (0x52, juce::ModifierKeys (mods), 0)), "other modifiers are left alone");
    check (! lattice->take (juce::KeyPress ('z', juce::ModifierKeys::commandModifier, 0)), "so is pattern undo");

    check (ed->keyPressed (chord), "the Standalone's editor uses the key");
    auto* window = dynamic_cast<juce::DocumentWindow*> (lattice->getWindow());
    check (window != nullptr && window->isVisible() && window->isOnDesktop(), "the window opens");
    if (window == nullptr)
        return finish();
    pump (100);

    auto* content = window->getContentComponent();
    check (window->getName().isNotEmpty() && content->getDescription().length() > 1000, "its text unfolds");
    const auto shot = content->createComponentSnapshot (content->getLocalBounds());
    check (countDrawn (shot, { 28, 28, 290, 386 }) > 290 * 386 / 2, "the first picture is drawn");
    check (countDrawn (shot, { 28, 434, 290, 114 }) > 1000, "so is the second");
    if (argc == 3 && juce::String (argv[1]) == "--write")
    {
        const auto file = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String::fromUTF8 (argv[2])).getChildFile ("lattice.png");
        file.deleteFile();
        juce::FileOutputStream out (file);
        check (out.openedOk() && juce::PNGImageFormat().writeImageToStream (window->createComponentSnapshot (window->getLocalBounds(), true, 2.0f), out),
               "written to " + file.getFullPathName());
    }

    check (window->keyPressed (chord) && ! window->isVisible(), "the same key closes it");
    check (ed->keyPressed (chord) && window->isVisible() && lattice->getWindow() == window, "and opens the same window again");
    check (window->keyPressed (escape) && ! window->isVisible(), "Esc closes it");
    ed->keyPressed (chord);
    window->closeButtonPressed();
    check (! window->isVisible(), "so does its close button");
    ed->keyPressed (chord);
    check (window->isVisible(), "left open: the editor takes it down with it");
    return finish();
}
