// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    Page tests (v1.14.0): the editor's pages, opened offscreen as EditorTests does.

      - PLAY is shown by default; its ENVELOPE, FILTER and MODULATION controls sit at exactly
        their v1.13 bounds; SOURCE, the scope, OUTPUT, the header and the SEQUENCER are on
        every page;
      - the tabs switch the page by a click and by Ctrl+1 .. Ctrl+4 (FX v1.15.0, GRAIN v1.16.5),
        with a hint on each; the FEEDBACK panel (its colour, neon::hot) is shown
        only on FEEDBACK, and its content area lies inside it, under the title;
      - the page shown is kept with the session ("page"), restored by a new editor, PLAY when
        the session has none;
      - the header: [<] box [>] [SAVE] [HOLD] [SCANLINES] [PLAY] [FEEDBACK] [FX] [GRAIN] "16 V" lights [?],
        in that order, none overlapping, inside the header band and the window, and every
        button's text at its full size (not shrunk to fit), at 75%, 100% and 150%;
      - on each page, no two shown controls overlap;
      - v1.16.2: MODULATION's [LFO] and [TOUCH] tabs show their text at full size.

    Build: cmake --build build --target PageTests. On Linux it needs an X display (xvfb-run).
*/
#include "plugin/NeonSynthProcessor.h"
#include "gui/NeonSynthEditor.h"
#include "EditorTestSupport.h"
#include <cmath>

using namespace editortest;

namespace
{
    constexpr int baseWidth = 1280, baseHeight = 860;

    // v1.13.0's bounds of the PLAY page's controls on the design grid (NeonSynthEditor::layout() then).
    struct Placed { const char* id; juce::Rectangle<int> bounds; };
    const Placed playBounds[] = {
        { "ampEnvButton", { 578, 363, 52, 22 } }, { "filterEnvButton", { 630, 363, 60, 22 } },   // v1.15.0: 52 px left, for PITCH
        { "pitchEnvButton", { 690, 363, 52, 22 } },
        { "adsrView", { 444, 392, 298, 116 } }, { "filterAdsrView", { 444, 392, 298, 116 } },
        // v1.16.1: the envelope row is five columns, 60 px apart (56 wide), for VEL on the AMP tab.
        { "attack", { 444, 516, 56, 52 } }, { "decay", { 504, 516, 56, 52 } },
        { "sustain", { 564, 516, 56, 52 } }, { "release", { 624, 516, 56, 52 } }, { "ampVel", { 684, 516, 56, 52 } },
        { "filterAttack", { 444, 516, 56, 52 } }, { "filterDecay", { 504, 516, 56, 52 } },
        { "filterSustain", { 564, 516, 56, 52 } }, { "filterRelease", { 624, 516, 56, 52 } },
        { "filterEnabled", { 872, 362, 64, 26 } }, { "cutoff", { 786, 412, 150, 26 } },
        { "filterMode", { 786, 444, 150, 24 } },
        { "filterRes", { 786, 474, 70, 42 } }, { "filterDrive", { 866, 474, 70, 42 } },
        { "filterEnvAmt", { 786, 550, 70, 42 } }, { "filterVel", { 866, 550, 70, 42 } },
        { "lfoShape", { 1022, 396, 150, 24 } }, { "lfoSync", { 1176, 396, 72, 24 } },
        { "lfoRate", { 1022, 424, 150, 26 } }, { "lfoDivision", { 1022, 425, 150, 24 } },
        { "lfoView", { 980, 460, 84, 70 } },
        { "lfoPitch", { 1068, 460, 60, 42 } }, { "lfoCutoff", { 1128, 460, 60, 42 } }, { "lfoAmp", { 1188, 460, 60, 42 } },
        { "bendRange", { 980, 544, 56, 42 } }, { "vibrato", { 1036, 544, 56, 42 } }, { "glide", { 1092, 544, 56, 42 } },
        { "legato", { 1156, 544, 92, 22 } }, { "bendBar", { 1156, 574, 92, 10 } }, { "wheelBar", { 1156, 600, 92, 10 } } };

    // On every page: SOURCE, the scope, OUTPUT, the header and the SEQUENCER.
    constexpr const char* everyPage[] = { "source", "waveform", "shapeView", "scopeButton", "scopeView", "gain", "width",
                                          "characterType", "meter", "presetBar", "hold", "scanlinesButton", "voiceCount",
                                          "helpButton", "playPageTab", "feedbackPageTab", "fxPageTab", "grainPageTab", "seqOn", "stepGrid" };

    // The header, left to right.
    constexpr const char* headerOrder[] = { "presetBar", "hold", "scanlinesButton", "playPageTab", "feedbackPageTab", "fxPageTab",
                                            "grainPageTab", "voiceCountReadout", "voiceCount", "helpButton" };
    const juce::Rectangle<int> headerBand (16, 14, 1248, 56);   // drawHeaderRule's band

    juce::Label* labelShowing (juce::Component& root, const juce::String& text)
    {
        if (auto* label = dynamic_cast<juce::Label*> (&root); label != nullptr && label->isVisible() && label->getText() == text)
            return label;
        for (auto* child : root.getChildren())
            if (auto* found = labelShowing (*child, text))
                return found;
        return nullptr;
    }

    /** Pixels of the FEEDBACK colour, its glow included (red-orange: green under 0.62 of red, not under blue). */
    int hotPixels (const juce::Image& image)
    {
        int count = 0;
        for (int y = 0; y < image.getHeight(); ++y)
            for (int x = 0; x < image.getWidth(); ++x)
            {
                const auto c = image.getPixelAt (x, y);
                count += c.getRed() > 40 && c.getRed() > c.getGreen() + 20
                             && (float) c.getGreen() < 0.62f * (float) c.getRed()   // not amber (green 0.7 of red)
                             && c.getGreen() >= c.getBlue() ? 1 : 0;                // not magenta (more blue than green)
            }
        return count;
    }

    int pageProperty (NeonSynthProcessor& p)   { return (int) p.getAPVTS().state.getProperty ("page", -1); }

    /** True if PLAY's controls (as on the AMP tab, SYNC off) are all shown (shown) or none is (! shown). */
    bool allShowing (juce::Component& ed, bool shown)
    {
        for (const auto& placed : playBounds)
        {
            const juce::String id (placed.id);
            if (id == "lfoDivision" || id == "filterAdsrView" || id == "filterAttack" || id == "filterDecay"
                || id == "filterSustain" || id == "filterRelease")
                continue;   // the FILTER envelope tab's, and SYNC's note length
            if (auto* c = find (ed, id); c == nullptr || showing (*c, ed) != shown)
                return false;
        }
        return true;
    }

    bool feedbackShown (juce::Component& ed)
    {
        auto* page = findType<FeedbackPage> (ed);
        return page != nullptr && showing (*page, ed);
    }

    bool fxShown (juce::Component& ed)   // v1.15.0
    {
        auto* page = findType<FxPage> (ed);
        return page != nullptr && showing (*page, ed);
    }

    bool grainShown (juce::Component& ed)   // v1.16.5
    {
        auto* page = findType<GrainPage> (ed);
        return page != nullptr && showing (*page, ed);
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    NeonSynthProcessor processor;
    processor.setRateAndBufferSizeDetails (48000.0, 512);
    processor.prepareToPlay (48000.0, 512);

    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditorAndMakeActive());
    if (editor == nullptr)
    {
        std::printf ("FAIL  the processor made no editor\n");
        return 1;
    }
    editor->setSize (baseWidth, baseHeight);
    pump (200);
    auto& ed = *editor;

    auto* playTab = dynamic_cast<juce::Button*> (find (ed, "playPageTab"));
    auto* feedbackTab = dynamic_cast<juce::Button*> (find (ed, "feedbackPageTab"));
    if (playTab == nullptr || feedbackTab == nullptr)
    {
        std::printf ("FAIL  the page tabs (playPageTab, feedbackPageTab) not found\n");
        return 1;
    }
    if (auto* countReadout = labelShowing (ed, "16 V"))
        countReadout->setComponentID ("voiceCountReadout");   // the readout has no ID of its own: named here for the header checks

    //==========================================================================
    std::printf ("PLAY by default, at exactly its v1.13 bounds\n");
    {
        check (playTab->getToggleState() && ! feedbackTab->getToggleState() && pageProperty (processor) == 0,
               "a new session shows PLAY, its tab lit");
        check (allShowing (ed, true) && ! feedbackShown (ed), "the PLAY controls are shown, the FEEDBACK panel is not");

        juce::StringArray moved;
        for (const auto& placed : playBounds)
            if (auto* c = find (ed, placed.id); c == nullptr || boundsIn (ed, *c) != placed.bounds)
                moved.add (juce::String (placed.id) + (c == nullptr ? juce::String (" missing") : " at " + boundsIn (ed, *c).toString()));
        check (moved.isEmpty(), "ENVELOPE, FILTER and MODULATION's " + juce::String ((int) std::size (playBounds)) + " controls at their bounds (v1.16.1)"
                                    + (moved.isEmpty() ? juce::String() : " (" + moved.joinIntoString (", ") + ")"));

        juce::StringArray outside;
        for (const auto& placed : playBounds)
            if (! Page::area.contains (placed.bounds))
                outside.add (placed.id);
        check (outside.isEmpty(), "and all of them inside the page's area " + Page::area.toString());

        const juce::Rectangle<int> fixedPanels[] = { { 16, 82, 400, 548 }, { 428, 82, 524, 262 }, { 964, 82, 300, 266 }, { 16, 642, 1248, 204 } };
        bool clear = true;
        for (const auto& panel : fixedPanels)
            clear = clear && ! panel.intersects (Page::area);
        check (clear, "the page's area meets none of SOURCE, the scope, OUTPUT and the SEQUENCER");
    }

    //==========================================================================
    std::printf ("\nThe tabs: a click, Ctrl+1 and Ctrl+2, hints\n");
    {
        check (playTab->getTooltip().contains ("Ctrl+1") && feedbackTab->getTooltip().contains ("Ctrl+2"),
               "each tab has a hint naming its key");

        const auto pagePixels = [&ed] { return hotPixels (ed.createComponentSnapshot (Page::area, true, 1.0f)); };
        const int hotOnPlay = pagePixels();

        feedbackTab->triggerClick();
        pump();
        check (pageProperty (processor) == 1 && feedbackTab->getToggleState() && ! playTab->getToggleState(),
               "a click on FEEDBACK shows it, lights its tab and keeps it in the session");
        check (feedbackShown (ed) && allShowing (ed, false), "the FEEDBACK panel is shown and the PLAY controls hidden");
        const int hotOnFeedback = pagePixels();
        check (hotOnFeedback > 1000 && hotOnPlay < 50, "the FEEDBACK panel is drawn in its colour, only on FEEDBACK ("
                                                          + juce::String (hotOnFeedback) + " red-orange pixels, " + juce::String (hotOnPlay) + " on PLAY)");
        check (neon::hot == juce::Colour (255, 104, 72), "its colour is the theme's neon::hot, (255, 104, 72)");
        const auto luminance = [] (juce::Colour c)
        {
            const auto channel = [] (juce::uint8 v) { const double x = v / 255.0; return x <= 0.04045 ? x / 12.92 : std::pow ((x + 0.055) / 1.055, 2.4); };
            return 0.2126 * channel (c.getRed()) + 0.7152 * channel (c.getGreen()) + 0.0722 * channel (c.getBlue());
        };
        const double ratio = (luminance (neon::hot) + 0.05) / (luminance (neon::crt::screenCentre) + 0.05);
        check (ratio >= 4.5, "and it reads on the tube glass, as the other hues do (" + juce::String (ratio, 1) + ":1, at least 4.5:1)");
        check (FeedbackPage::panel.contains (FeedbackPage::contentArea()) && FeedbackPage::contentArea().getY() >= FeedbackPage::panel.getY() + 30
                   && ! FeedbackPage::contentArea().isEmpty(),
               "its content area (for P2's knobs) lies inside the panel, under the title row");

        juce::StringArray missing;
        for (const auto* id : everyPage)
            if (auto* c = find (ed, id); c == nullptr || ! showing (*c, ed))
                missing.add (id);
        check (missing.isEmpty(), "SOURCE, the scope, OUTPUT, the header and the SEQUENCER stay on FEEDBACK"
                                      + (missing.isEmpty() ? juce::String() : " (not shown: " + missing.joinIntoString (", ") + ")"));

        const auto ctrl = [&ed] (int key) { return ed.keyPressed (juce::KeyPress (key, juce::ModifierKeys::commandModifier, 0)); };
        check (ctrl ('1') && pageProperty (processor) == 0 && playTab->getToggleState() && allShowing (ed, true) && ! feedbackShown (ed),
               "Ctrl+1 shows PLAY");
        check (ctrl ('2') && pageProperty (processor) == 1 && feedbackTab->getToggleState() && feedbackShown (ed), "Ctrl+2 shows FEEDBACK");
        check (ctrl ('3') && pageProperty (processor) == 2 && fxShown (ed) && ! feedbackShown (ed) && allShowing (ed, false),
               "Ctrl+3 shows FX (v1.15.0)");
        auto* grainTab = dynamic_cast<juce::Button*> (find (ed, "grainPageTab"));
        check (ctrl ('4') && pageProperty (processor) == 3 && grainShown (ed) && ! fxShown (ed) && allShowing (ed, false)
                   && grainTab != nullptr && grainTab->getToggleState(),
               "Ctrl+4 shows GRAIN (v1.16.5)");
        juce::StringArray missingOnGrain;
        for (const auto* id : everyPage)
            if (auto* c = find (ed, id); c == nullptr || ! showing (*c, ed))
                missingOnGrain.add (id);
        check (missingOnGrain.isEmpty(), "SOURCE, the scope, OUTPUT, the header and the SEQUENCER stay on GRAIN"
                                             + (missingOnGrain.isEmpty() ? juce::String() : " (not shown: " + missingOnGrain.joinIntoString (", ") + ")"));
        check (grainTab != nullptr && grainTab->getTooltip().contains ("Ctrl+4"), "the GRAIN tab has a hint naming Ctrl+4");
        check (! ed.keyPressed (juce::KeyPress ('1', juce::ModifierKeys(), 0)) && pageProperty (processor) == 3, "1 without Ctrl does not switch");

        playTab->triggerClick();
        pump();
        check (pageProperty (processor) == 0 && allShowing (ed, true) && ! feedbackShown (ed), "a click on PLAY goes back");
    }

    //==========================================================================
    std::printf ("\nOn each page, no two shown controls overlap\n");
    constexpr const char* tabIds[] = { "playPageTab", "feedbackPageTab", "fxPageTab", "grainPageTab" };
    constexpr const char* pageNames[] = { "PLAY", "FEEDBACK", "FX", "GRAIN" };
    for (int page = 0; page < 4; ++page)
    {
        if (auto* tab = dynamic_cast<juce::Button*> (find (ed, tabIds[page])))
            tab->triggerClick();
        pump();
        const auto shown = shownNamed (ed);
        juce::StringArray overlaps;
        for (int i = 0; i < shown.size(); ++i)
            for (int j = i + 1; j < shown.size(); ++j)
                if (boundsIn (ed, *shown[i]).intersects (boundsIn (ed, *shown[j])))
                    overlaps.add (shown[i]->getComponentID() + "/" + shown[j]->getComponentID());
        check (overlaps.isEmpty(), juce::String (pageNames[page]) + ": " + juce::String (shown.size()) + " controls, none overlapping"
                                       + (overlaps.isEmpty() ? juce::String() : " (" + overlaps.joinIntoString (", ") + ")"));
    }
    playTab->triggerClick();
    pump();

    //==========================================================================
    std::printf ("\nThe header, at 75%%, 100%% and 150%%\n");
    for (const float scale : { 0.75f, 1.0f, 1.5f })
    {
        ed.setSize (juce::roundToInt (baseWidth * scale), juce::roundToInt (baseHeight * scale));
        const auto where = juce::String (juce::roundToInt (scale * 100.0f)) + "%";
        const auto band = headerBand.toFloat() * scale;

        juce::StringArray problems;
        juce::Rectangle<float> previous;
        juce::String previousId;
        for (const auto* id : headerOrder)
        {
            auto* c = find (ed, id);
            if (c == nullptr || ! showing (*c, ed)) { problems.add (juce::String (id) + " not shown"); continue; }
            const auto r = ed.getLocalArea (c, c->getLocalBounds().toFloat());
            if (! band.contains (r) || ! ed.getLocalBounds().toFloat().contains (r))
                problems.add (juce::String (id) + " outside the header " + r.toString());
            if (previousId.isNotEmpty() && r.getX() < previous.getRight())
                problems.add (previousId + "/" + id + " overlap or out of order");
            previous = r;
            previousId = id;
        }
        check (problems.isEmpty(), where + ": [<] box [>] [SAVE] [HOLD] [SCANLINES] [PLAY] [FEEDBACK] [FX] [GRAIN] 16 V, the lights, [?] in order, "
                                           "none overlapping, inside the header" + (problems.isEmpty() ? juce::String() : " (" + problems.joinIntoString ("; ") + ")"));

        // The preset bar's own four parts (<, the name, >, SAVE), in order inside it.
        juce::StringArray barProblems;
        if (auto* bar = find (ed, "presetBar"))
        {
            juce::Array<juce::Component*> parts;
            for (auto* child : bar->getChildren())
                if (child->isVisible())
                    parts.add (child);
            std::sort (parts.begin(), parts.end(), [] (auto* a, auto* b) { return a->getX() < b->getX(); });
            for (int i = 0; i < parts.size(); ++i)
                if (! bar->getLocalBounds().contains (parts[i]->getBounds()) || (i > 0 && parts[i]->getX() < parts[i - 1]->getRight()))
                    barProblems.add (parts[i]->getName());
            if (parts.size() != 4)
                barProblems.add (juce::String (parts.size()) + " parts");
        }
        check (barProblems.isEmpty(), where + ": the preset bar's <, name, > and SAVE inside it, in order"
                                              + (barProblems.isEmpty() ? juce::String() : " (" + barProblems.joinIntoString (", ") + ")"));

        // Not clipped: each header button's "[TEXT]" fits at the look's full size (the look shrinks
        // text that would not fit, so a too-narrow button shows smaller text rather than clipping it).
        juce::StringArray shrunk;
        std::function<void (juce::Component&)> scan = [&] (juce::Component& c)
        {
            if (auto* b = dynamic_cast<juce::TextButton*> (&c); b != nullptr && b->isVisible()
                && headerBand.contains (boundsIn (ed, *b) / scale))
            {
                const auto font = b->getLookAndFeel().getTextButtonFont (*b, b->getHeight());
                const float needed = juce::GlyphArrangement::getStringWidth (font, "[" + b->getButtonText() + "]");
                if (needed > (float) b->getWidth() - 4.0f)
                    shrunk.add (b->getButtonText() + " needs " + juce::String (needed, 1) + " of " + juce::String (b->getWidth() - 4));
            }
            for (auto* child : c.getChildren())
                scan (*child);
        };
        scan (ed);
        if (auto* readout = dynamic_cast<juce::Label*> (find (ed, "voiceCountReadout")))
            for (const auto* text : { "16 V", "MONO" })
                if (const float w = juce::GlyphArrangement::getStringWidth (readout->getFont(), text); w > (float) readout->getWidth())
                    shrunk.add (juce::String (text) + " needs " + juce::String (w, 1) + " of " + juce::String (readout->getWidth()));
        check (shrunk.isEmpty(), where + ": every header button's text and the voice readout fit at full size"
                                         + (shrunk.isEmpty() ? juce::String() : " (" + shrunk.joinIntoString ("; ") + ")"));
    }
    ed.setSize (baseWidth, baseHeight);

    //==========================================================================
    std::printf ("\nMODULATION's LFO / TOUCH tabs (v1.16.2): their text fits, in the title row\n");
    for (const auto* id : { "lfoTabButton", "touchTabButton" })
    {
        auto* b = dynamic_cast<juce::TextButton*> (find (ed, id));
        if (b == nullptr) { check (false, juce::String ("a tab button ") + id); continue; }
        const auto font = b->getLookAndFeel().getTextButtonFont (*b, b->getHeight());
        const float needed = juce::GlyphArrangement::getStringWidth (font, "[" + b->getButtonText() + "]");
        check (needed <= (float) b->getWidth() - 4.0f && boundsIn (ed, *b).getY() == 367,
               "[" + b->getButtonText() + "] needs " + juce::String (needed, 1) + " of " + juce::String (b->getWidth() - 4) + ", at y 367");
    }

    //==========================================================================
    std::printf ("\nThe help page (with its PAGES section) still fits\n");
    if (auto* help = dynamic_cast<HelpOverlay*> (find (ed, "helpOverlay")))
        for (size_t column = 0; column < 2; ++column)
        {
            // The last line's descent (its trailing gap) may reach the frame; the text itself must not.
            const float bottom = help->getColumnBottom (column), frame = help->getFrameBottom();
            check (bottom <= frame, juce::String (column == 0 ? "left" : "right") + " column: the text ends at y " + juce::String (bottom, 1)
                                        + ", inside the frame (" + juce::String (frame, 1) + ")");
        }
    else check (false, "the help page found");

    //==========================================================================
    std::printf ("\nThe page is kept with the session\n");
    {
        feedbackTab->triggerClick();
        pump();
        processor.editorBeingDeleted (editor.get());
        editor.reset();
        editor.reset (processor.createEditorAndMakeActive());
        pump();
        auto* tab = editor != nullptr ? dynamic_cast<juce::Button*> (find (*editor, "feedbackPageTab")) : nullptr;
        check (editor != nullptr && tab != nullptr && tab->getToggleState() && feedbackShown (*editor) && allShowing (*editor, false),
               "a reopened editor shows the FEEDBACK page it was closed on");

        processor.editorBeingDeleted (editor.get());
        editor.reset();
        processor.getAPVTS().state.removeProperty ("page", nullptr);
        editor.reset (processor.createEditorAndMakeActive());
        pump();
        check (editor != nullptr && ! feedbackShown (*editor) && allShowing (*editor, true) && pageProperty (processor) == 0,
               "a session saved before v1.14 (no page) opens on PLAY");

        processor.editorBeingDeleted (editor.get());
        editor.reset();
        processor.getAPVTS().state.setProperty ("page", 7, nullptr);
        editor.reset (processor.createEditorAndMakeActive());
        pump();
        check (editor != nullptr && grainShown (*editor) && pageProperty (processor) == 3, "a page number past the last opens the last page (GRAIN)");
    }

    processor.editorBeingDeleted (editor.get());
    editor.reset();
    processor.releaseResources();
    return finish();
}
