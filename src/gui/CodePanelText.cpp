// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/CodePanelText.h"
#include "NeonPanelSources.h"

namespace neon::codepanel
{
namespace
{
    bool isWordChar (juce::juce_wchar c) noexcept   { return juce::CharacterFunctions::isLetterOrDigit (c) || c == '_'; }

    /** A cell is one character of source, or the whole value (never split across rows). */
    struct Cell
    {
        juce::String text;
        bool isValue = false;
        int width() const noexcept   { return text.length(); }
        bool isSpace() const noexcept { return ! isValue && text == " "; }
    };

    std::vector<Cell> cellsOf (const juce::String& line, const juce::String& identifier, const juce::String& value)
    {
        std::vector<Cell> cells;
        const int n = line.length(), idLength = identifier.length();
        for (int i = 0; i < n;)
        {
            // Whole word: not after a word character or '.', not before a word character (code_panel.py's rule).
            const bool starts = idLength > 0 && line.substring (i, i + idLength) == identifier
                             && (i == 0 || (! isWordChar (line[i - 1]) && line[i - 1] != '.'))
                             && (i + idLength >= n || ! isWordChar (line[i + idLength]));
            if (starts)
            {
                cells.push_back ({ value, true });
                i += idLength;
            }
            else
            {
                cells.push_back ({ juce::String::charToString (line[i]), false });
                ++i;
            }
        }
        return cells;
    }

    void addCells (Row& row, std::vector<Cell>::const_iterator from, std::vector<Cell>::const_iterator to)
    {
        for (auto c = from; c != to; ++c)
        {
            if (! c->isValue && ! row.pieces.empty() && ! row.pieces.back().isValue)
                row.pieces.back().text += c->text;
            else
                row.pieces.push_back ({ c->text, c->isValue });
        }
    }

    /** Adds one source line's rows. */
    void addLine (std::vector<Row>& rows, const juce::String& line, int lineNumber,
                  const juce::String& identifier, const juce::String& value, int width)
    {
        // Most of a file: nothing to replace and no need to wrap.
        if (line.length() <= width && (identifier.isEmpty() || ! line.contains (identifier)))
        {
            rows.push_back ({ lineNumber, { { line, false } } });
            return;
        }
        const int indent = line.length() - line.trimStart().length();
        const auto cells = cellsOf (line, identifier, value);
        auto from = cells.cbegin();
        bool first = true;
        for (;;)
        {
            const int limit = first ? width : juce::jmax (8, width - (indent + 4));
            Row row;
            row.lineNumber = first ? lineNumber : 0;
            if (! first)
                row.pieces.push_back ({ juce::String::repeatedString (" ", indent + 4), false });

            // Fits as it is?
            int used = 0;
            auto end = from;
            while (end != cells.cend() && used + end->width() <= limit)
                used += (end++)->width();
            if (end == cells.cend())
            {
                addCells (row, from, end);
                rows.push_back (std::move (row));
                break;
            }

            // Break at the last space that fits; with none, before the cell that does not fit
            // (a value wider than the row goes alone, so the row always takes at least one cell).
            auto cut = end;
            for (auto c = end; c != from; --c)
                if (c->isSpace())
                {
                    cut = c;
                    break;
                }
            if (cut == from)
                cut = std::next (from);
            addCells (row, from, cut);
            rows.push_back (std::move (row));

            from = cut;
            while (from != cells.cend() && from->isSpace())
                ++from;
            first = false;
            if (from == cells.cend())
                break;
        }
    }
}

Entry find (const juce::String& parameterID)
{
    for (const auto& b : bindings)
        if (parameterID == b.parameterID)
            return { &blocks[b.block], &b };
    return {};
}

juce::String codeValue (const Binding& binding, float parameterValue)
{
    switch (binding.kind)
    {
        case Kind::boolean: return parameterValue >= 0.5f ? "true" : "false";
        case Kind::integer:
        case Kind::index:   return juce::String (juce::roundToInt (parameterValue));
        case Kind::real:    break;
    }
    const double v = (double) parameterValue * (double) binding.scale;
    // About five significant figures (the knob's float carries no more), trailing zeros dropped
    // but one kept: 0.35f, 2000.0f, 0.001f, 12.5f.
    const int decimals = v == 0.0 ? 1 : juce::jlimit (1, 4, 4 - (int) std::floor (std::log10 (std::abs (v))));
    auto text = juce::String (v, decimals);
    if (text.containsChar ('.'))
    {
        text = text.trimCharactersAtEnd ("0");
        if (text.endsWithChar ('.'))
            text << "0";
    }
    else
    {
        text << ".0";
    }
    if (text == "-0.0")
        text = "0.0";
    return text + "f";
}

juce::String Row::plainText() const
{
    juce::String s;
    for (const auto& p : pieces)
        s << p.text;
    return s;
}

std::vector<Row> layOut (const Entry& entry, const juce::String& value, int width)
{
    std::vector<Row> rows;
    if (! entry)
        return rows;
    int lineNumber = entry.block->first;
    for (const auto& line : juce::StringArray::fromLines (juce::String::fromUTF8 (entry.block->code)))
        addLine (rows, line, lineNumber++, entry.binding->identifier, value, width);
    return rows;
}

juce::StringArray sourceLines (const juce::String& file)
{
    const auto name = file.fromLastOccurrenceOf ("/", false, false);
    for (int i = 0; i < NeonPanelSources::namedResourceListSize; ++i)
    {
        if (name != NeonPanelSources::originalFilenames[i])
            continue;
        int size = 0;
        const auto* data = NeonPanelSources::getNamedResource (NeonPanelSources::namedResourceList[i], size);
        juce::StringArray lines;
        // On '\n' only, as GitHub numbers lines; trimEnd drops a Windows checkout's '\r'.
        lines.addTokens (juce::String::fromUTF8 (data, size), "\n", {});
        for (auto& line : lines)
            line = line.replace ("\t", "    ").trimEnd();
        if (lines.size() > 0 && lines[lines.size() - 1].isEmpty())
            lines.remove (lines.size() - 1);   // after the last newline
        return lines;
    }
    return {};
}

Document layOutFile (const Entry& entry, const juce::String& value, const juce::StringArray& lines, int width)
{
    Document document;
    if (! entry)
        return document;
    document.rows.reserve ((size_t) lines.size() + 64);
    int lineNumber = 0;
    for (const auto& line : lines)
    {
        ++lineNumber;
        const bool inBlock = lineNumber >= entry.block->first && lineNumber <= entry.block->last;
        const auto before = (int) document.rows.size();
        if (lineNumber == entry.block->first)
            document.blockRow = before;
        addLine (document.rows, line, lineNumber, inBlock ? entry.binding->identifier : "", value, width);
        if (inBlock)
            document.blockRows += (int) document.rows.size() - before;
    }
    return document;
}

juce::String sourceUrl (const Block& block, const juce::String& version)
{
    return "https://github.com/kv244/NeonSynth/blob/v" + version + "/" + juce::String (block.file)
         + "#L" + juce::String (block.first) + "-L" + juce::String (block.last);
}
}
