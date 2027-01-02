// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include "gui/CodePanelEntries.h"

/**
    The live code panel's text (v1.18.0): which lines of source stand behind a parameter, the
    value to put in them, and the rows they take once wrapped. No drawing here (CodePanel does
    that), so the tests can check every entry without a window.

    The table is CodePanelEntries.h, written by tests/code_panel.py from the // @code markers in
    src/; the wrap rule below is the one that script checks every block against (at most 8 rows).
*/
namespace neon::codepanel
{
    /** The panel's width in characters (IBM Plex Mono 12 across 446 design units) and its tallest. */
    inline constexpr int columns = 81;
    inline constexpr int maxRows = 8;

    /** One parameter's entry: the block, and how its value goes into the lines. */
    struct Entry
    {
        const Block* block = nullptr;
        const Binding* binding = nullptr;
        explicit operator bool() const noexcept   { return block != nullptr; }
    };

    /** The entry for a parameter ID; empty if it has none. */
    Entry find (const juce::String& parameterID);

    /** The value as the code holds it: the parameter's value times the binding's scale, written
        as a C++ literal of its kind ("0.35f", "2000.0f", "12", "true"). */
    juce::String codeValue (const Binding& binding, float parameterValue);

    /** A piece of a row: source text, or the value standing for the identifier. */
    struct Piece
    {
        juce::String text;
        bool isValue = false;
    };

    /** One row on the panel: its source line number (0 on a wrapped continuation) and its pieces. */
    struct Row
    {
        int lineNumber = 0;
        std::vector<Piece> pieces;
        juce::String plainText() const;
    };

    /** The block's lines with every whole-word occurrence of the identifier replaced by `value`,
        wrapped to `width` characters at the last space before it, each continuation indented by
        its line's own indent + 4. A value is never split. */
    std::vector<Row> layOut (const Entry& entry, const juce::String& value, int width = columns);

    /** The lines of a source file a block names ("src/dsp/Echo.h"), from the copy compiled into the
        plug-in (v1.18.3): the very text this build came from, tabs as 4 spaces. Empty if it has none. */
    juce::StringArray sourceLines (const juce::String& file);

    /** The whole file on rows (v1.18.3), wrapped as layOut does and with its own indentation. The
        value stands for the identifier in the block's lines only. */
    struct Document
    {
        std::vector<Row> rows;
        int blockRow = 0, blockRows = 0;   // where the block's rows are
    };
    Document layOutFile (const Entry& entry, const juce::String& value, const juce::StringArray& lines, int width = columns);

    /** The source on GitHub at `ref`, a tag ("v1.18.0") or a commit, lines first to last. */
    juce::String sourceUrl (const Block& block, const juce::String& ref);
}
