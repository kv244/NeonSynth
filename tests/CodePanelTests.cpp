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
      - The link: github.com/kv244/NeonSynth/blob/v<version>/<file>#L<first>-L<last>.

    Build with CMake:  cmake --build build --target CodePanelTests; run it, it exits non-zero on failure.
*/
#include "EditorTestSupport.h"
#include "plugin/NeonSynthProcessor.h"
#include "gui/CodePanelText.h"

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
        check (cp::sourceUrl (b, "1.18.0") == "https://github.com/kv244/NeonSynth/blob/v1.18.0/src/dsp/CytomicSvf.h#L174-L177",
               "the link is the lines at the release's tag");
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    testTable();
    testValues();
    testLayout();
    testLink();
    return finish();
}
