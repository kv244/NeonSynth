// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    The live code panel (v1.18.0): gui/CodePanelText (.h, .cpp) and the table tests/code_panel.py
    writes from the // @code markers (gui/CodePanelEntries.h).

      - The table: every host parameter has an entry; each entry's lines match the source file
        at those line numbers, so the link at the release's tag shows exactly what the panel shows.
      - Values: written as C++ literals of their kind, with the processor's scaling (% to 0..1).
      - Layout: every identifier occurrence becomes the value, never split; lines wrap at a space
        with the continuation indented; every entry fits in 8 rows with the widest value.
      - The link: github.com/kv244/NeonSynth/blob/<ref>/<file>#L<first>-L<last>, where the ref is
        v<version>, or the commit in a private build.
      - The panel in the editor: a gesture shows it with the value; automation and a preset load
        do not; a learnt controller does; it stays until Esc or its x; the wheel and the
        scroll bar go through the block's whole file, which matches the source; [CODE] off, a page change and MIDI learn hide it; [CODE] is kept with the state; the
        link opens the URL; it never overlaps the update notice's strip.

    Build with CMake:  cmake --build build --target CodePanelTests; run it, it exits non-zero on failure.
*/
#include "EditorTestSupport.h"
#include "plugin/NeonSynthProcessor.h"
#include "gui/CodePanelText.h"
#include "gui/CodePanel.h"
#include "gui/NeonSynthEditor.h"

using namespace editortest;
namespace cp = neon::codepanel;

namespace
{
    juce::File sourceRoot()   { return juce::File (NEONSYNTH_TESTS_DIR).getParentDirectory(); }

    /** The panel's view of a file's lines: tabs as 4 spaces, trailing space dropped, the block's
        common indent removed (code_panel.py's display_lines). */
    juce::StringArray displayLines (const juce::StringArray& raw)
    {
        juce::StringArray lines;
        int cut = std::numeric_limits<int>::max();
        for (auto l : raw)
        {
            l = l.replace ("\t", "    ").trimEnd();
            lines.add (l);
            if (l.isNotEmpty())
                cut = juce::jmin (cut, l.length() - l.trimStart().length());
        }
        if (cut == std::numeric_limits<int>::max())
            cut = 0;
        for (auto& l : lines)
            l = l.substring (cut);
        return lines;
    }

    void testTable()
    {
        std::printf ("\nThe table\n");
        NeonSynthProcessor processor;
        int missing = 0;
        for (auto* p : processor.getParameters())
            if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (p))
                if (! cp::find (withId->paramID))
                {
                    ++missing;
                    std::printf ("    no entry: %s\n", withId->paramID.toRawUTF8());
                }
        check (missing == 0, "every host parameter has an entry");
        check (! cp::find ("noSuchParameter"), "an unknown ID has none");

        int mismatched = 0;
        for (const auto& b : cp::blocks)
        {
            // Split on '\n' only, as GitHub numbers lines (a stray \r or \f must not shift them).
            juce::StringArray all;
            all.addTokens (sourceRoot().getChildFile (b.file).loadFileAsString(), "\n", {});
            juce::StringArray raw;
            for (int i = b.first; i <= b.last; ++i)
                raw.add (all[i - 1]);
            const auto expected = displayLines (raw).joinIntoString ("\n");
            if (expected != juce::String::fromUTF8 (b.code))
            {
                ++mismatched;
                std::printf ("    differs from the file: %s L%d-L%d\n", b.file, b.first, b.last);
            }
            check (b.last >= b.first, juce::String (b.file) + ": lines in order");
            check (all[b.first - 2].contains ("// @code") && all[b.last].contains ("// @end"),
                   juce::String (b.file) + " L" + juce::String (b.first) + ": between its markers");
        }
        check (mismatched == 0, "every block is its file's lines (run python tests/code_panel.py after an edit)");
    }

    void testValues()
    {
        std::printf ("\nValues\n");
        const cp::Binding pct { "x", 0, "x", 0.01f, cp::Kind::real };
        const cp::Binding hz  { "x", 0, "x", 1.0f, cp::Kind::real };
        const cp::Binding ms  { "x", 0, "x", 0.001f, cp::Kind::real };
        check (cp::codeValue (pct, 35.0f) == "0.35f", "35% is 0.35f");
        check (cp::codeValue (pct, 0.0f) == "0.0f", "0% is 0.0f");
        check (cp::codeValue (pct, -100.0f) == "-1.0f", "-100% is -1.0f");
        check (cp::codeValue (hz, 2000.0f) == "2000.0f", "2000 Hz is 2000.0f");
        check (cp::codeValue (hz, 0.01f) == "0.01f", "10 ms (in seconds) is 0.01f");
        check (cp::codeValue (ms, 1.0f) == "0.001f", "1 ms is 0.001f");
        check (cp::codeValue ({ "x", 0, "x", 1.0f, cp::Kind::integer }, 12.0f) == "12", "an integer");
        check (cp::codeValue ({ "x", 0, "x", 1.0f, cp::Kind::index }, 3.0f) == "3", "a choice's position");
        check (cp::codeValue ({ "x", 0, "x", 1.0f, cp::Kind::boolean }, 1.0f) == "true", "on is true");
        check (cp::codeValue ({ "x", 0, "x", 1.0f, cp::Kind::boolean }, 0.0f) == "false", "off is false");

        const auto cutoff = cp::find ("cutoff");
        check (cutoff && cp::codeValue (*cutoff.binding, 2000.0f) == "2000.0f", "CUTOFF's value is in Hz");
        const auto mix = cp::find ("echoMix");
        check (mix && cp::codeValue (*mix.binding, 50.0f) == "0.5f", "ECHO MIX's value is 0..1");
    }

    void testLayout()
    {
        std::printf ("\nLayout\n");
        const auto cutoff = cp::find ("cutoff");
        const auto rows = cp::layOut (cutoff, "2000.0f");
        bool sawValue = false, sawIdentifier = false;
        for (const auto& r : rows)
            for (const auto& p : r.pieces)
            {
                sawValue = sawValue || (p.isValue && p.text == "2000.0f");
                sawIdentifier = sawIdentifier || (! p.isValue && p.text.contains (cutoff.binding->identifier));
            }
        check (sawValue && ! sawIdentifier, "the identifier is replaced by the value");
        check (! rows.empty() && rows.front().lineNumber == cutoff.block->first, "rows carry their line numbers");

        // Whole words only: "mix" is not replaced inside "remix" or "s.mix" unless it is the identifier.
        const cp::Block block { "x.h", 10, 11, "float remix = mix + s.mix;\nmixer (mix);" };
        const cp::Binding binding { "x", 0, "mix", 1.0f, cp::Kind::real };
        const auto wordRows = cp::layOut ({ &block, &binding }, "V");
        check (wordRows.size() == 2 && wordRows[0].plainText() == "float remix = V + s.mix;"
                   && wordRows[1].plainText() == "mixer (V);",
               "only whole words, not after a '.'");

        // Wrapping: at the last space, the continuation indented by the line's indent + 4, numbered 0.
        const cp::Block longBlock { "x.h", 1, 1, "    total = alpha + beta + gamma + delta;" };
        const cp::Binding none { "x", 0, "zzz", 1.0f, cp::Kind::real };
        const auto wrapped = cp::layOut ({ &longBlock, &none }, "V", 24);
        check (wrapped.size() == 2 && wrapped[0].plainText() == "    total = alpha + beta"
                   && wrapped[1].plainText() == "        + gamma + delta;" && wrapped[1].lineNumber == 0,
               "a long line wraps at a space, indented");

        // A value is never split.
        const cp::Block valueBlock { "x.h", 1, 1, "y = abcdefgh + v;" };
        const cp::Binding v { "x", 0, "v", 1.0f, cp::Kind::real };
        const auto kept = cp::layOut ({ &valueBlock, &v }, "123456789", 20);
        bool whole = false;
        for (const auto& r : kept)
            for (const auto& p : r.pieces)
                whole = whole || (p.isValue && p.text == "123456789");
        check (whole, "a value stays in one piece");

        // Every entry fits in the panel with the widest value a parameter can take.
        int tooTall = 0;
        for (const auto& b : cp::bindings)
        {
            const auto entry = cp::find (b.parameterID);
            const auto n = (int) cp::layOut (entry, "-20000.0f").size();
            if (n > cp::maxRows)
            {
                ++tooTall;
                std::printf ("    %s: %d rows\n", b.parameterID, n);
            }
        }
        check (tooTall == 0, "every entry fits in 8 rows");
    }

    void testLink()
    {
        std::printf ("\nThe link\n");
        const cp::Block b { "src/dsp/CytomicSvf.h", 174, 177, "" };
        check (cp::sourceUrl (b, "v1.18.0") == "https://github.com/kv244/NeonSynth/blob/v1.18.0/src/dsp/CytomicSvf.h#L174-L177",
               "the link is the lines at the release's tag");
    }

    void testSources()
    {
        std::printf ("\nThe files it scrolls through\n");
        int wrong = 0;
        for (const auto& b : cp::bindings)
        {
            const auto entry = cp::find (b.parameterID);
            const auto lines = cp::sourceLines (entry.block->file);
            juce::StringArray onDisk;
            onDisk.addTokens (sourceRoot().getChildFile (entry.block->file).loadFileAsString(), "\n", {});
            if (lines.isEmpty() || lines.size() != onDisk.size() - 1)
                ++wrong;
            for (int i = 0; i < lines.size(); ++i)
                if (lines[i] != onDisk[i].replace ("\t", "    ").trimEnd())
                {
                    ++wrong;
                    break;
                }
            const auto document = cp::layOutFile (entry, "VALUE", lines);
            const auto first = (size_t) document.blockRow;
            bool sawValue = false, outside = false;
            for (size_t i = 0; i < document.rows.size(); ++i)
                for (const auto& p : document.rows[i].pieces)
                    if (p.isValue)
                        (i >= first && i < first + (size_t) document.blockRows ? sawValue : outside) = true;
            if (! sawValue || outside || document.rows[first].lineNumber != entry.block->first)
                ++wrong;
        }
        check (wrong == 0, "every entry's file is compiled in, line for line, with the value in its block only");
        check (cp::sourceLines ("src/none.h").isEmpty(), "an unknown file is empty");
    }

    int indexOf (juce::AudioProcessor& p, const juce::String& id)
    {
        const auto& params = p.getParameters();
        for (int i = 0; i < params.size(); ++i)
            if (const auto* q = dynamic_cast<const juce::AudioProcessorParameterWithID*> (params[i]); q != nullptr && q->paramID == id)
                return i;
        return -1;
    }

    juce::MouseEvent mouseAt (juce::Component& c, juce::Point<float> at)
    {
        return { juce::Desktop::getInstance().getMainMouseSource(), at, {}, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                 &c, &c, juce::Time(), at, juce::Time(), 1, false };
    }

    void gesture (juce::AudioProcessor& p, const juce::String& id, float normalised)
    {
        auto* param = p.getParameters()[indexOf (p, id)];
        param->beginChangeGesture();
        param->setValueNotifyingHost (normalised);
        param->endChangeGesture();
    }

    void testPanel()
    {
        std::printf ("\nThe panel in the editor\n");
        NeonSynthProcessor processor;
        processor.getMidiLearn().setDefaultFile ({});
        processor.getMidiLearn().forgetAll();
        std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditorAndMakeActive());
        auto* ed = dynamic_cast<NeonSynthEditor*> (editor.get());
        check (ed != nullptr, "the editor opens");
        if (ed == nullptr)
            return;
        auto& panel = ed->getCodePanel();
        panel.useManualClock();
        auto* codeButton = dynamic_cast<juce::Button*> (find (*ed, "codeButton"));
        check (codeButton != nullptr && codeButton->getToggleState(), "[CODE] is on by default");
        check (! panel.isVisible(), "hidden until a control moves");

        // Automation: no gesture, no panel.
        processor.getParameters()[indexOf (processor, "cutoff")]->setValueNotifyingHost (0.5f);
        panel.tick();
        check (! panel.isVisible(), "host automation does not show it");

        // A user's change.
        auto* cutoff = dynamic_cast<juce::RangedAudioParameter*> (processor.getParameters()[indexOf (processor, "cutoff")]);
        gesture (processor, "cutoff", cutoff->convertTo0to1 (2000.0f));
        panel.tick();
        check (panel.isVisible() && panel.getShownParameter() == indexOf (processor, "cutoff"), "moving CUTOFF shows its code");
        check (panel.getValueText() == "2000.0f", "with its value as the code holds it: " + panel.getValueText());
        // CMakeLists.txt sets the ref: the version's tag, or the commit in a private build (40 hex digits).
        const juce::String ref { NEONSYNTH_SOURCE_REF };
        check (ref == "v" + CodePanel::versionString() || (ref.length() == 40 && ref.containsOnly ("0123456789abcdef")),
               "the source ref is the version's tag or a commit: " + ref);
        check (panel.getUrl().startsWith ("https://github.com/kv244/NeonSynth/blob/" + ref + "/src/dsp/CytomicSvf.h#L"),
               "linked at that ref: " + panel.getUrl());
        check (panel.getBottom() == CodePanel::defaultBottom && panel.getX() == CodePanel::left && panel.getWidth() == CodePanel::width,
               "over the bottom of the view's display");
        check (panel.getY() >= 168, "below the update notice's strip (bottom 166)");

        // v1.18.2: SLOW's bar takes the bottom of the scope; the panel moves up to sit above it.
        if (auto* scope = dynamic_cast<OscilloscopeView*> (find (*ed, "scopeView")))
        {
            scope->getSlow().setSlow (true);
            check (panel.getBottom() == CodePanel::slowBottom && panel.getBottom() == 296 && panel.getY() >= 128,
                   "SLOW on: bottom-anchored at 296, still inside the display");
            scope->getSlow().setSlow (false);
            check (panel.getBottom() == CodePanel::defaultBottom && panel.getBottom() == 332, "SLOW off: back at 332");
        }
        else check (false, "the scope is an OscilloscopeView");

        // The value follows the knob while it shows.
        cutoff->setValueNotifyingHost (cutoff->convertTo0to1 (500.0f));
        panel.tick();
        check (panel.getValueText() == "500.0f", "the value follows the knob");

        // It stays: no timer closes it, only Esc.
        for (int i = 0; i < 600; ++i)
            panel.tick();   // 20 s
        check (panel.isVisible() && panel.getAlpha() == 1.0f, "still there 20 s after the change");
        const juce::KeyPress esc (juce::KeyPress::escapeKey);
        check (ed->keyPressed (esc) && ! panel.isVisible(), "Esc closes it");
        panel.tick();
        check (! panel.isVisible(), "and it stays closed");
        check (! ed->keyPressed (esc), "Esc with no panel is not used: the host may have it");

        // Esc in the middle of a drag: the end of the gesture does not bring it back.
        cutoff->beginChangeGesture();
        panel.tick();
        check (panel.isVisible(), "a new change shows it again");
        ed->keyPressed (esc);
        cutoff->endChangeGesture();
        panel.tick();
        check (! panel.isVisible(), "letting go of the knob after Esc does not");

        // The x, for a host that keeps Esc.
        gesture (processor, "echoMix", 0.5f);
        panel.tick();
        check (panel.isVisible() && panel.getValueText() == "0.5f", "ECHO MIX shows 0.5f (50%)");
        panel.mouseUp (mouseAt (panel, panel.getCloseArea().getCentre().toFloat()));
        check (! panel.isVisible(), "the x closes it");

        // Scrolling: the whole file, the block's lines marked by their numbers.
        gesture (processor, "cutoff", cutoff->convertTo0to1 (2000.0f));
        panel.tick();
        const auto entry = cp::find ("cutoff");
        const auto lines = cp::sourceLines (entry.block->file);
        const int closedHeight = panel.getHeight();
        check (! panel.isScrolling() && panel.getFirstLine() == entry.block->first, "it opens on the block");
        juce::MouseWheelDetails wheel {};
        wheel.deltaY = 0.5f;   // up
        panel.mouseWheelMove (mouseAt (panel, { 100.0f, 40.0f }), wheel);
        check (panel.isScrolling() && panel.getHeight() == 52 + 14 * cp::maxRows && panel.getHeight() > closedHeight
                   && panel.getBottom() == CodePanel::defaultBottom,
               "the wheel opens it to 8 rows, its bottom where it was");
        check (panel.getFirstLine() > 0 && panel.getFirstLine() < entry.block->first
                   && panel.getRowText (0) == lines[panel.getFirstLine() - 1], "and shows the lines above the block");
        for (int i = 0; i < 100; ++i)
            panel.tick();
        check (panel.isVisible() && panel.isScrolling(), "it stays where it was scrolled to");
        panel.scrollRows (-100000);
        check (panel.getFirstLine() == 1 && panel.getRowText (0) == lines[0], "up to the file's first line");
        panel.scrollRows (100000);
        check (panel.getRowText (cp::maxRows - 1) == lines[lines.size() - 1], "down to its last");
        if (auto* bar = dynamic_cast<juce::ScrollBar*> (panel.getChildComponent (0)))
        {
            bar->setCurrentRangeStart (0.0, juce::sendNotificationSync);
            check (panel.getFirstLine() == 1, "the scroll bar moves it too");
        }
        else check (false, "the panel has a scroll bar");
        gesture (processor, "cutoff", cutoff->convertTo0to1 (3000.0f));
        panel.tick();
        check (panel.isScrolling() && panel.getFirstLine() == 1, "the same control leaves it scrolled");
        gesture (processor, "echoMix", 0.5f);
        panel.tick();
        check (! panel.isScrolling() && panel.getFirstLine() == cp::find ("echoMix").block->first, "another control shows its own block");

        // The link.
        juce::Array<juce::URL> opened;
        panel.openUrl = [&opened] (const juce::URL& u) { opened.add (u); };
        const auto link = panel.getLinkArea().getCentre();
        panel.mouseUp (mouseAt (panel, link.toFloat()));
        check (opened.size() == 1 && opened[0].toString (true) == panel.getUrl(),
               "clicking the link opens the lines on GitHub: " + (opened.isEmpty() ? juce::String ("nothing") : opened[0].toString (true)));

        // A page change hides it.
        ed->keyPressed (juce::KeyPress ('2', juce::ModifierKeys::commandModifier, 0));
        panel.tick();
        check (! panel.isVisible(), "a page change hides it");

        // A learnt controller shows it.
        auto& learn = processor.getMidiLearn();
        const int res = indexOf (processor, "filterRes");
        learn.arm (res);
        juce::MidiBuffer m;
        m.addEvent (juce::MidiMessage::controllerEvent (1, 71, 10), 0);
        learn.process (m);   // learnt
        panel.tick();
        check (! panel.isVisible(), "learning itself shows nothing");
        m.clear();
        m.addEvent (juce::MidiMessage::controllerEvent (1, 71, 64), 0);
        learn.process (m);
        panel.tick();
        check (panel.isVisible() && panel.getShownParameter() == res, "a learnt controller shows its code");
        learn.forgetAll();

        // [CODE] off: nothing, kept with the state.
        codeButton->triggerClick();
        pump (50);
        check (! panel.isVisible() && ! panel.isOn(), "[CODE] off hides it");
        gesture (processor, "cutoff", 0.3f);
        panel.tick();
        check (! panel.isVisible(), "and moving a control then shows nothing");
        check (! (bool) processor.getAPVTS().state.getProperty ("codePanel", true),
               "[CODE] is kept with the state");
        codeButton->triggerClick();
        pump (50);
        check (panel.isOn(), "[CODE] back on");

        // A control with no parameter shows nothing; a preset load shows nothing.
        processor.setCurrentProgram (1);
        panel.tick();
        check (! panel.isVisible(), "a preset load does not show it");
    }
}

/** --shot <folder>: writes the editor with the panel showing (CUTOFF, then ECHO FEEDBACK on the
    FX page) as PNGs at 2x, for the manual and for a look. */
static int shots (const juce::File& folder)
{
    NeonSynthProcessor processor;
    std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditorAndMakeActive());
    auto* ed = dynamic_cast<NeonSynthEditor*> (editor.get());
    if (ed == nullptr)
        return 1;
    folder.createDirectory();
    ed->getCodePanel().useManualClock();
    const auto save = [&] (const juce::String& name)
    {
        const auto image = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        folder.getChildFile (name).deleteFile();
        juce::FileOutputStream out (folder.getChildFile (name));
        juce::PNGImageFormat().writeImageToStream (image, out);
    };
    const auto write = [&] (const juce::String& name, const juce::String& id, float value01)
    {
        gesture (processor, id, value01);
        for (int i = 0; i < 8; ++i)
            ed->getCodePanel().tick();
        pump (100);
        save (name);
    };
    write ("code-panel-cutoff.png", "cutoff", 0.62f);
    ed->keyPressed (juce::KeyPress ('3', juce::ModifierKeys::commandModifier, 0));
    pump (100);
    write ("code-panel-echo.png", "echoFeedback", 0.4f);
    ed->keyPressed (juce::KeyPress ('1', juce::ModifierKeys::commandModifier, 0));
    pump (100);
    write ("code-panel-attack.png", "attack", 0.2f);

    ed->getCodePanel().scrollRows (-3);   // v1.18.3: scrolled into the file around the block
    pump (50);
    save ("code-panel-scrolled.png");

    // The README's and the site's hero (docs/images/hero-v1.18.png, at 1x): preset 127, Inharmonic Bell
    // Garden, playing (CUSTOM harmonics, RING, CHORD on STEPS, steps by chance), with FOLD, a resonant
    // driven filter, its envelope and a Random LFO on CUTOFF added, in the SPECTRUM view. CUTOFF is
    // nudged so the panel shows the filter's lines over its curve.
    NeonSynthProcessor heroProcessor;
    heroProcessor.setCurrentProgram (127);
    heroProcessor.getAPVTS().state.setProperty ("view", 1, nullptr);
    const std::pair<const char*, float> heroSettings[] {
        { "foldMix", 45.0f }, { "foldDrive", 4.0f }, { "foldVel", 2.0f }, { "chopOvertone", 35.0f },
        { "cutoff", 2400.0f }, { "filterRes", 65.0f }, { "filterDrive", 30.0f }, { "filterEnvAmt", 1.5f },
        { "lfoShape", 4.0f }, { "lfoRate", 6.0f }, { "lfoCutoff", 1.2f }, { "seqSwing", 0.25f },
        { "seqSync", 0.0f } };             // no host here: the internal clock, as the Standalone runs
    for (const auto& [id, plain] : heroSettings)
    {
        auto* p = heroProcessor.getAPVTS().getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (plain));
    }
    constexpr double heroRate = 48000.0;
    constexpr int heroBlock = 256;
    heroProcessor.setRateAndBufferSizeDetails (heroRate, heroBlock);
    heroProcessor.prepareToPlay (heroRate, heroBlock);
    std::unique_ptr<juce::AudioProcessorEditor> heroEditor (heroProcessor.createEditorAndMakeActive());
    auto* hero = dynamic_cast<NeonSynthEditor*> (heroEditor.get());
    if (hero == nullptr)
        return 1;
    hero->getCodePanel().useManualClock();
    juce::AudioBuffer<float> heroBuffer (2, heroBlock);
    juce::MidiBuffer noMidi;
    const auto play = [&]
    {
        heroBuffer.clear();
        heroProcessor.processBlock (heroBuffer, noMidi);
    };
    bool heroReached = false;
    for (int i = 0; i < 20 * static_cast<int> (heroRate) / heroBlock && ! heroReached; ++i)
    {
        play();
        if (i % 6 == 0)
            pump (5);
        heroReached = i > 750 && heroProcessor.getSequencerPlayhead() == 11;   // from 4 s: every voice has played
    }
    if (! heroReached)
        return 1;
    for (int k = 0; k < 8; ++k)            // a little into step 12, so its chord and the views are under way
    {
        play();
        pump (20);
    }
    gesture (heroProcessor, "cutoff", heroProcessor.getAPVTS().getParameter ("cutoff")->getValue() + 0.004f);
    for (int i = 0; i < 8; ++i)
        hero->getCodePanel().tick();
    pump (100);
    const auto heroImage = hero->createComponentSnapshot (hero->getLocalBounds(), true, 1.0f);
    folder.getChildFile ("hero-v1.18.png").deleteFile();
    juce::FileOutputStream heroOut (folder.getChildFile ("hero-v1.18.png"));
    juce::PNGImageFormat().writeImageToStream (heroImage, heroOut);

    // The manual's Figure 1 capture (docs/figures/compose_ui.py fig01, ui-oscillator-running.png at
    // 1.5x = 1920 x 1290): every parameter at its default except Sawtooth, LFO CUTOFF +1.5 oct, LFO
    // RATE 2 Hz and RUN on, rendered until the playhead reaches step 9 so voices, scope and meters are live.
    NeonSynthProcessor figProcessor;
    auto& apvts = figProcessor.getAPVTS();
    const auto setPlain = [&] (const char* id, float plain)
    {
        auto* p = apvts.getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (plain));
    };
    setPlain ("waveform", 3.0f);
    setPlain ("lfoCutoff", 1.5f);
    setPlain ("lfoRate", 2.0f);
    setPlain ("seqOn", 1.0f);
    setPlain ("seqSync", 0.0f);        // no host here: the internal clock, as the Standalone runs; SYNC shown on below
    constexpr double rate = 48000.0;
    constexpr int block = 256;
    figProcessor.setRateAndBufferSizeDetails (rate, block);
    figProcessor.prepareToPlay (rate, block);
    std::unique_ptr<juce::AudioProcessorEditor> figEditor (figProcessor.createEditorAndMakeActive());
    juce::AudioBuffer<float> buffer (2, block);
    juce::MidiBuffer none;
    bool reached = false;
    for (int i = 0; i < 20 * static_cast<int> (rate) / block; ++i)
    {
        buffer.clear();
        figProcessor.processBlock (buffer, none);
        if (i % 8 == 0)
            pump (5);
        if (figProcessor.getSequencerPlayhead() == 8)
        {
            for (int k = 0; k < 12; ++k)       // a little into step 9, so the voice and scope are under way
            {
                buffer.clear();
                figProcessor.processBlock (buffer, none);
            }
            reached = true;
            break;
        }
    }
    if (! reached)
        return 1;
    setPlain ("seqSync", 1.0f);        // the default the figure shows; no block runs after this
    pump (200);
    const auto figImage = figEditor->createComponentSnapshot (figEditor->getLocalBounds(), true, 1.5f);
    folder.getChildFile ("ui-oscillator-running.png").deleteFile();
    juce::FileOutputStream figOut (folder.getChildFile ("ui-oscillator-running.png"));
    juce::PNGImageFormat().writeImageToStream (figImage, figOut);
    return 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    if (argc > 2 && juce::String (argv[1]) == "--shot")
        return shots (juce::File (juce::String (argv[2])));
    testTable();
    testValues();
    testLayout();
    testLink();
    testSources();
    testPanel();
    return finish();
}
