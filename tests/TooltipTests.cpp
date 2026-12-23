// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    Mouse-over hints (v1.18.3, asked for by Julian): every control explains itself, in one look.

      - On every page, source, tab and view, and with the Standalone's Save dialog and update notice open,
        whatever is under the pointer has a hint. The window is scanned point by point, as
        juce::TooltipWindow looks it up, so a new control or view without a hint fails here.
        Only backgrounds, scroll bars and the window's resize corner have none.
      - The look: CrtLookAndFeel's, bright green on the dark tube, every line starting at the
        same left edge, inside the window, and zoomed with it.

    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target TooltipTests
    Run the resulting TooltipTests executable; it exits non-zero on failure.
    --write <folder> also saves some hints as PNGs at 200%, for review.
    On Linux it needs an X display (in CI: xvfb-run).
*/
#include "EditorTestHelpers.h"
#include "gui/PatternRow.h"
#include "gui/RecordControls.h"
#include "gui/UpdateNotice.h"

using namespace editortest;

namespace
{
    constexpr int scanStep = 4;   // design units: finer than the smallest control

    /** The parts that are only a background, so they need no hint. */
    bool isBackground (const juce::Component& c, const juce::Component& content)
    {
        for (const auto* id : { "presetBar", "abCompare", "codePanel" })   // their gaps; their buttons are checked
            if (c.getComponentID() == id)
                return true;
        return &c == &content || dynamic_cast<const PatternRow*> (&c) != nullptr
            || dynamic_cast<const juce::ResizableCornerComponent*> (&c) != nullptr
            || dynamic_cast<const juce::ScrollBar*> (&c) != nullptr;
    }

    juce::String describe (const juce::Component& c)
    {
        for (auto* p = &c; p != nullptr; p = p->getParentComponent())
            if (p->getComponentID().isNotEmpty())
                return p->getComponentID() + (p == &c ? juce::String() : " > \"" + c.getName() + "\"");
        return "\"" + c.getName() + "\"";
    }

    /** Fails with the names of the components in `area` that show no hint under the pointer. */
    void checkHints (juce::Component& ed, const juce::String& state, juce::Rectangle<int> area = { baseWidth, baseHeight })
    {
        pump (100);
        juce::StringArray missing;
        juce::Array<juce::Component*> hinted;
        for (int y = area.getY(); y < area.getBottom(); y += scanStep)
            for (int x = area.getX(); x < area.getRight(); x += scanStep)
            {
                auto* c = ed.getComponentAt (x, y);
                if (c == nullptr)
                    continue;
                auto* client = dynamic_cast<juce::TooltipClient*> (c);
                if (client != nullptr && client->getTooltip().isNotEmpty())
                    hinted.addIfNotAlreadyThere (c);
                else if (! isBackground (*c, *ed.getChildComponent (0)))
                    missing.addIfNotAlreadyThere (describe (*c));
            }
        check (missing.isEmpty() && ! hinted.isEmpty(),
               state + ": " + juce::String (hinted.size()) + " parts, each with a hint"
                   + (missing.isEmpty() ? juce::String() : " (missing: " + missing.joinIntoString (", ") + ")"));
    }

    void click (juce::Component& ed, const juce::String& id)
    {
        auto* button = dynamic_cast<juce::Button*> (find (ed, id));
        if (button == nullptr)
        {
            check (false, "a button with ID " + id);
            return;
        }
        button->triggerClick();
        pump();
    }

    /** The first text pixel's x on each line of text: `ink` rows separated by empty ones. */
    juce::Array<int> lineStarts (const juce::Image& image, juce::Colour ink)
    {
        juce::Array<int> starts;
        int start = -1;
        for (int y = 2; y < image.getHeight() - 2; ++y)   // inside the frame
        {
            int first = -1;
            for (int x = 2; x < image.getWidth() - 2 && first < 0; ++x)
                if (image.getPixelAt (x, y).getGreen() > ink.getGreen() / 2)
                    first = x;
            if (first >= 0)
                start = start < 0 ? first : juce::jmin (start, first);
            else if (start >= 0)
            {
                starts.add (start);
                start = -1;
            }
        }
        return starts;
    }
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Standalone);   // it has the most controls
    EditorFixture fixture;
    juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined);
    if (! fixture.open())
        return 1;
    auto& processor = fixture.processor;
    auto& ed = *fixture.editor;
    ed.setVisible (true);   // getComponentAt looks only into what is visible

    //==========================================================================
    std::printf ("Everything under the pointer has a hint\n");
    for (const auto* page : { "playPageTab", "feedbackPageTab", "fxPageTab", "grainPageTab" })
    {
        click (ed, page);
        for (int source = 0; source < 4; ++source)
        {
            set (processor, "source", (float) source);
            checkHints (ed, juce::String (page) + ", " + sourceNames[source]);
        }
    }
    click (ed, "playPageTab");
    set (processor, "source", 0.0f);
    for (const auto* tab : { "ringTabButton", "sourceTabButton", "filterEnvButton", "pitchEnvButton", "ampEnvButton",
                             "touchTabButton", "lfoTabButton", "lfoSync", "spectrumButton", "harmonicsButton" })
    {
        click (ed, tab);
        checkHints (ed, tab);
    }
    set (processor, "arp", 1.0f);   // v1.18.3: ARP swaps the hints of MODE, STEPS and the step grid
    checkHints (ed, "ARP on", { 0, 640, baseWidth, 220 });
    set (processor, "arp", 0.0f);
    click (ed, "scopeButton");
    if (auto* scope = findType<OscilloscopeView> (ed))
    {
        scope->getSlow().setSlow (true);
        checkHints (ed, "SLOW");
        scope->getSlow().setSlow (false);
    }

    //==========================================================================
    std::printf ("\nThe Standalone's own parts\n");
    if (auto* notice = findType<UpdateNotice> (ed))
    {
        check (true, "the update notice exists");
        for (auto* button : { &notice->downloadButton, &notice->skipButton, &notice->hideButton })
            check (button->getTooltip().isNotEmpty(), button->getButtonText() + " has a hint");
    }
    else
        check (false, "the update notice exists");

    auto* neonEditor = dynamic_cast<NeonSynthEditor*> (&ed);
    if (auto* controls = neonEditor != nullptr ? neonEditor->getRecordControls() : nullptr)
    {
        auto& dialog = controls->dialog;
        dialog.open ("Take", juce::File::getSpecialLocation (juce::File::tempDirectory), 10.0, 48000.0);
        pump (100);
        juce::StringArray missing;
        int parts = 0;
        for (int y = 0; y < baseHeight; y += scanStep)
            for (int x = 0; x < baseWidth; x += scanStep)
                if (auto* c = ed.getComponentAt (x, y); c != nullptr && c != &dialog && dialog.isParentOf (c))
                {
                    ++parts;
                    if (auto* client = dynamic_cast<juce::TooltipClient*> (c); client == nullptr || client->getTooltip().isEmpty())
                        missing.addIfNotAlreadyThere (describe (*c));
                }
        check (parts > 0 && missing.isEmpty(), "the Save dialog's parts each have a hint"
                                                   + (missing.isEmpty() ? juce::String() : " (missing: " + missing.joinIntoString (", ") + ")"));
        dialog.close();
    }
    else
        check (false, "the Standalone has the Save dialog");

    //==========================================================================
    std::printf ("\nThe look\n");
    auto* window = findType<juce::TooltipWindow> (ed);
    check (window != nullptr, "the editor has a tooltip window");
    if (window == nullptr)
        return finish();
    check (dynamic_cast<CrtLookAndFeel*> (&window->getLookAndFeel()) != nullptr, "it has the CRT look");
    const auto ink = window->findColour (juce::TooltipWindow::textColourId);
    check (ink == neon::green, "the text is bright green");

    const auto showTipOf = [&] (const char* id)
    {
        auto* c = find (ed, id);
        auto* client = dynamic_cast<juce::TooltipClient*> (c);
        if (client != nullptr)
            window->displayTip (c->localPointToGlobal (c->getLocalBounds().getCentre()), client->getTooltip());
        return client != nullptr;
    };
    for (const auto* id : { "foldVel", "chord", "arp", "arpOct", "helpButton", "gain", "seqGate", "stepGrid" })
        check (showTipOf (id) && ed.getLocalBounds().contains (boundsIn (ed, *window)), juce::String (id) + ": the hint is inside the window");

    // Three lines whose first letters have a straight left edge: every line starts at the same x.
    window->displayTip (ed.localPointToGlobal (juce::Point<int> (300, 300)), "HHHH HHHH HHHH\nHH\nHHHHHHHH");
    const auto starts = lineStarts (window->createComponentSnapshot (window->getLocalBounds(), true, 1.0f), ink);
    check (starts.size() == 3 && starts[0] == starts[1] && starts[1] == starts[2] && starts[0] < 16, "short and long lines start at the same left edge");

    const int widthAt100 = boundsIn (ed, *window).getWidth();
    ed.setSize (baseWidth * 3 / 2, baseHeight * 3 / 2);
    pump();
    check (std::abs (boundsIn (ed, *window).getWidth() - widthAt100 * 3 / 2) <= 2, "at 150% the hint is 150% as wide");
    ed.setSize (baseWidth, baseHeight);
    pump();

    //==========================================================================
    if (argc == 3 && juce::String (argv[1]) == "--write")
    {
        const juce::File folder = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String::fromUTF8 (argv[2]));
        folder.createDirectory();
        for (const auto* id : { "foldVel", "chord", "spectrumButton", "seqRate" })
            if (showTipOf (id))
            {
                const auto area = boundsIn (ed, *window).expanded (100, 60).getIntersection (ed.getLocalBounds());
                const auto file = folder.getChildFile (juce::String ("tooltip-") + id + ".png");
                file.deleteFile();
                juce::FileOutputStream out (file);
                check (out.openedOk() && juce::PNGImageFormat().writeImageToStream (ed.createComponentSnapshot (area, true, 2.0f), out),
                       "wrote " + file.getFileName());
            }
    }
    return finish();
}
