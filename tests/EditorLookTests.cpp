// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    How the window looks: the view buttons and the ? button, SCANLINES, the CRT look, every view painting at every size, and what is kept with the plugin's state.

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

    //==========================================================================
    std::printf ("\nView buttons and the ? button\n");
    {
        auto* scope = find (ed, "scopeView");
        auto* spectrum = find (ed, "spectrumView");
        auto* scopeButton = dynamic_cast<juce::Button*> (find (ed, "scopeButton"));
        auto* spectrumButton = dynamic_cast<juce::Button*> (find (ed, "spectrumButton"));
        auto* helpButton = dynamic_cast<juce::Button*> (find (ed, "helpButton"));

        auto* crt = dynamic_cast<NeonSynthEditor*> (&ed);

        if (scope && spectrum && scopeButton && spectrumButton && helpButton && crt)
        {
            spectrumButton->triggerClick();
            pump();
            check (showing (*spectrum, ed) && ! showing (*scope, ed), "SPECTRUM shows the spectrum instead of the scope");
            scopeButton->triggerClick();
            pump();
            check (showing (*scope, ed) && ! showing (*spectrum, ed), "SCOPE shows the scope again");

            // v1.17.1: ? opens the user manual, through a stub so that no test opens a viewer or a browser.
            auto& crtEd = *crt;
            juce::Array<juce::String> opened;
            crtEd.openUrl = [&opened] (const juce::URL& url) { opened.add (url.toString (false)); };
            juce::Array<juce::File> openedFiles;
            bool viewerOpens = true;   // false: no program could open the PDF
            crtEd.openFile = [&openedFiles, &viewerOpens] (const juce::File& file) { openedFiles.add (file); return viewerOpens; };
            check (helpButton->getTooltip() == "Open the user manual", "? says \"Open the user manual\"");

            const auto folder = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("neonsynth-manual-test");
            folder.deleteRecursively();
            folder.createDirectory();
            crtEd.manualFolders = { folder };
            helpButton->triggerClick();
            pump();
            check (opened.size() == 1 && opened[0] == "https://github.com/kv244/NeonSynth/blob/master/docs/NeonSynth-User-Manual.md",
                   "? opens the manual on GitHub when no PDF is installed");

            const auto pdf = folder.getChildFile ("NeonSynth-User-Manual-" + juce::String (NEONSYNTH_VERSION_STRING) + ".pdf");
            pdf.replaceWithText ("%PDF-1.4");
            opened.clear();
            helpButton->triggerClick();
            pump();
            check (openedFiles.size() == 1 && openedFiles[0] == pdf && opened.isEmpty(),
                   "? opens the installed PDF by its path when it is found, named for this version");

            viewerOpens = false;
            openedFiles.clear();
            helpButton->triggerClick();
            pump();
            check (openedFiles.size() == 1 && opened.size() == 1 && opened[0].startsWith ("https://github.com/"),
                   "when nothing can open the PDF, ? opens the manual on GitHub instead");
            viewerOpens = true;

            folder.getChildFile ("NeonSynth-User-Manual-0.0.1.pdf").replaceWithText ("%PDF-1.4");
            pdf.deleteFile();
            opened.clear();
            helpButton->triggerClick();
            pump();
            check (opened.size() == 1 && opened[0].startsWith ("https://github.com/"), "a PDF of another version is not the one opened");
            folder.deleteRecursively();
            crtEd.manualFolders.clear();
            crtEd.openUrl = [] (const juce::URL&) {};   // nothing opens from here on
            crtEd.openFile = [] (const juce::File&) { return true; };
        }
        else check (false, "view buttons, views and ? found");
    }

    //==========================================================================
    std::printf ("\nSCANLINES (v1.10.0)\n");
    {
        auto* overlay = find (ed, "scanlines");
        auto* button = dynamic_cast<juce::Button*> (find (ed, "scanlinesButton"));
        auto* knob = find (ed, "attack");
        if (overlay != nullptr && button != nullptr && knob != nullptr)
        {
            check (showing (*overlay, ed) && button->getToggleState(), "the scanlines are on by default");
            auto* content = overlay->getParentComponent();
            const auto centre = content->getLocalPoint (knob, knob->getLocalBounds().getCentre());
            check (content->getComponentAt (centre) == knob, "a click on a knob reaches the knob through the scanlines");
            button->triggerClick();
            pump();
            check (! showing (*overlay, ed) && ! button->getToggleState()
                       && ! (bool) processor.getAPVTS().state.getProperty ("scanlines", true),
                   "SCANLINES turns them off, and the choice is kept with the session");
            button->triggerClick();
            pump();
            check (showing (*overlay, ed), "and on again");
        }
        else check (false, "scanlines overlay and SCANLINES button found");
    }

    //==========================================================================
    std::printf ("\nThe CRT look (v1.10.0): legible, and drawn once\n");
    {
        // Text on the tube glass: the phosphor colours and the four hues (as the frame and the
        // controls use them) against the brightest part of the glass, at least WCAG AA (4.5:1).
        juce::StringArray weak;
        const auto glass = neon::crt::screenCentre;
        const std::pair<const char*, juce::Colour> inks[] = {
            { "phosphor", neon::crt::phosphor }, { "phosphorDim", neon::crt::phosphorDim },
            { "cyan", neon::cyan }, { "magenta", neon::magenta }, { "amber", neon::amber }, { "green", neon::green } };
        for (const auto& [name, ink] : inks)
            if (contrast (ink, glass) < 4.5)
                weak.add (juce::String (name) + " " + juce::String (contrast (ink, glass), 1) + ":1");
        check (weak.isEmpty(), "text colours reach 4.5:1 against the tube glass" + (weak.isEmpty() ? juce::String() : " (too faint: " + weak.joinIntoString (", ") + ")"));

        auto* crtEditor = dynamic_cast<NeonSynthEditor*> (&ed);
        auto* scope = dynamic_cast<OscilloscopeView*> (find (ed, "scopeView"));
        auto* meter = dynamic_cast<LevelMeter*> (find (ed, "meter"));
        if (crtEditor != nullptr && scope != nullptr && meter != nullptr)
        {
            // Two frames of a playing synth, some timer ticks apart: the backdrop, the scope's
            // graticule and the meter's scale are drawn for the first and only copied for the second.
            auto counts = [&] { return std::array<int, 3> { crtEditor->getBackdrop().getRedrawCount(),
                                                            scope->getBackdrop().getRedrawCount(),
                                                            meter->getBackdrop().getRedrawCount() }; };
            play (processor, true);
            pump (70);
            (void) ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f);
            const auto first = counts();
            play (processor, true);
            pump (140);
            (void) ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f);
            const auto second = counts();
            play (processor, false);
            check (first[0] >= 1 && first[1] >= 1 && first[2] >= 1 && first == second,
                   "the backdrop, the scope's graticule and the meter's scale are drawn once, then reused");

            ed.setSize (juce::roundToInt (baseWidth * 1.5f), juce::roundToInt (baseHeight * 1.5f));
            (void) ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f);
            check (counts()[0] == second[0] + 1, "a new window size draws the backdrop again, once, at the new size");
            ed.setSize (baseWidth, baseHeight);
            (void) ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f);
        }
        else check (false, "editor, scope and meter found");

        // States the size sweep below does not show, saved for a look (NEONSYNTH_SNAPSHOT_DIR).
        set (processor, "seqOn", 1.0f);
        for (int i = 0; i < 6; ++i)
            play (processor, true);   // about 0.5 s at 48 kHz: the playhead moves a few steps
        pump (70);
        saveSnapshot (ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f), "100-sequencer-running");
        play (processor, false);
        set (processor, "seqOn", 0.0f);

        set (processor, "filterEnabled", 0.0f);
        saveSnapshot (ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f), "100-filter-off");
        set (processor, "filterEnabled", 1.0f);

        // A pop-up menu, drawn the way the look-and-feel draws one (opening a real menu
        // window needs a window manager, which the test's virtual display does not have).
        if (auto* combo = dynamic_cast<juce::ComboBox*> (find (ed, "filterMode")))
        {
            auto& lf = combo->getLookAndFeel();
            const int rowHeight = 24, width = 220, rows = combo->getNumItems();
            juce::Image menu (juce::Image::ARGB, width, rows * rowHeight + 8, true);
            {
                juce::Graphics g (menu);
                lf.drawPopupMenuBackground (g, width, menu.getHeight());
                for (int i = 0; i < rows; ++i)
                    lf.drawPopupMenuItem (g, { 0, 4 + i * rowHeight, width, rowHeight }, false, true, i == 1,
                                          combo->getItemId (i) == combo->getSelectedId(), false,
                                          combo->getItemText (i), {}, nullptr, nullptr);
            }
            saveSnapshot (menu, "100-popup-menu");
            check (rows > 0 && menu.getPixelAt (width / 2, rowHeight + 4 + rowHeight / 2) != menu.getPixelAt (width / 2, 2),
                   "a pop-up menu draws, with its highlighted row standing out");
        }
    }

    //==========================================================================
    std::printf ("\nEvery view paints, at every size, for every source\n");
    {
        auto* spectrumButton = dynamic_cast<juce::Button*> (find (ed, "spectrumButton"));
        auto* scopeButton = dynamic_cast<juce::Button*> (find (ed, "scopeButton"));
        int painted = 0, blank = 0;
        juce::StringArray problems;

        for (const float scale : { 0.75f, 1.0f, 1.5f })
        {
            ed.setSize (juce::roundToInt (baseWidth * scale), juce::roundToInt (baseHeight * scale));
            for (int source = 0; source < 4; ++source)
            {
                set (processor, "source", (float) source);
                play (processor, true);
                for (int view = 0; view < 2; ++view)
                {
                    (view == 0 ? scopeButton : spectrumButton)->triggerClick();
                    {
                        pump (70);   // two timer ticks: views refresh from the voices

                        // The FILTER envelope tab too, once per size and source (with the scope).
                        const int tabs = view == 0 ? 2 : 1;
                        for (int tab = 0; tab < tabs; ++tab)
                        {
                            if (tab == 1)
                                showEnvTab (ed, 1);

                            const auto image = ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f);
                            // Look at them: set NEONSYNTH_SNAPSHOT_DIR to a folder. (JUCE's call instead of std::getenv,
                            // which MSVC deprecates.)
                            if (const auto dir = juce::SystemStats::getEnvironmentVariable ("NEONSYNTH_SNAPSHOT_DIR", {}); dir.isNotEmpty() && image.isValid())
                                if (juce::File (dir).createDirectory().wasOk())
                                {
                                    // FileOutputStream appends to an existing file: start each image afresh.
                                    const auto file = juce::File (dir).getChildFile (juce::String (juce::roundToInt (scale * 100)) + "-" + sourceNames[source]
                                                                                     + (view == 0 ? "-scope" : "-spectrum")
                                                                                     + (tab == 1 ? "-filterenv" : "") + ".png");
                                    file.deleteFile();
                                    if (juce::FileOutputStream out (file); out.openedOk())
                                        juce::PNGImageFormat().writeImageToStream (image, out);
                                }
                            ++painted;
                            if (! image.isValid() || image.getWidth() != ed.getWidth() || image.getHeight() != ed.getHeight())
                                problems.add (juce::String (scale) + "x " + sourceNames[source]);

                            // A drawn editor is far from one flat colour: sample a grid of pixels.
                            juce::Colour first = image.getPixelAt (0, 0);
                            bool varied = false;
                            for (int y = 0; y < image.getHeight() && ! varied; y += 17)
                                for (int x = 0; x < image.getWidth() && ! varied; x += 13)
                                    varied = image.getPixelAt (x, y) != first;
                            if (! varied)
                                ++blank;

                            if (tab == 1)
                                showEnvTab (ed, 0);
                        }
                    }
                }
                play (processor, false);
            }
        }

        check (problems.isEmpty(), juce::String (painted) + " snapshots (3 sizes x 4 sources x 2 views, plus the FILTER envelope tab) painted at the window's size"
                                       + (problems.isEmpty() ? juce::String() : " (failed: " + problems.joinIntoString (", ") + ")"));
        check (blank == 0, "none of them is a blank image");
    }

    //==========================================================================
    std::printf ("\nThe envelope tab, the SOURCE tab and SCANLINES are kept with the plugin's state\n");
    {
        showEnvTab (ed, 1);
        showSourceTab (ed, 1);   // v1.13.0
        if (auto* scanlinesButton = dynamic_cast<juce::Button*> (find (ed, "scanlinesButton")))
            scanlinesButton->triggerClick();   // off
        pump();   // a click arrives as a message
        processor.editorBeingDeleted (editor.get());   // what a host's wrapper does before deleting the editor
        editor.reset();
        editor.reset (processor.createEditorAndMakeActive());
        pump();
        auto* button = editor != nullptr ? dynamic_cast<juce::Button*> (find (*editor, "filterEnvButton")) : nullptr;
        check (editor != nullptr && button != nullptr && button->getToggleState()
                   && allShowing (*editor, filterEnvControls, std::size (filterEnvControls), true)
                   && allShowing (*editor, ampEnvControls, std::size (ampEnvControls), false),
               "a reopened editor shows the FILTER tab it was closed on");
        auto* overlay = editor != nullptr ? find (*editor, "scanlines") : nullptr;
        check (overlay != nullptr && ! overlay->isVisible(), "and with the scanlines off, as it was closed");
        auto* ringTab = editor != nullptr ? dynamic_cast<juce::Button*> (find (*editor, "ringTabButton")) : nullptr;
        check (editor != nullptr && ringTab != nullptr && ringTab->getToggleState()
                   && allShowing (*editor, ringControls, std::size (ringControls), true),
               "and on the RING tab it was closed on (v1.13.0)");
        if (editor != nullptr)
        {
            showEnvTab (*editor, 0);
            showSourceTab (*editor, 0);
        }
    }

    return finish();
}
