// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "state/Favourites.h"
#include "plugin/MidiLearn.h"

namespace
{
    bool isFavouriteLine (const juce::String& line)
    {
        return (line.startsWith (Favourites::factoryPrefix) && line.length() > Favourites::factoryPrefix.length())
            || (line.startsWith (Favourites::userPrefix) && line.length() > Favourites::userPrefix.length());
    }

    /** One line's bytes (no '\n') as text, or "" if they are not a line we would ever write. */
    juce::String validLine (const char* start, size_t numBytes)
    {
        if (numBytes > 0 && start[numBytes - 1] == '\r')
            --numBytes;   // a file edited on Windows
        if (numBytes == 0 || numBytes > (size_t) Favourites::maxLineLength * 4)
            return {};
        for (size_t i = 0; i < numBytes; ++i)
            if (const auto c = (unsigned char) start[i]; c < 0x20 || c == 0x7f)
                return {};   // control characters (NUL included): binary, not a line of ours
        if (! juce::CharPointer_UTF8::isValidString (start, (int) numBytes))
            return {};
        const auto line = juce::String::fromUTF8 (start, (int) numBytes);
        return line.length() <= Favourites::maxLineLength && line.trim().isNotEmpty() ? line : juce::String();
    }
}

juce::File Favourites::defaultFolder()
{
    return MidiLearn::defaultFileLocation().getParentDirectory();
}

Favourites::Favourites (const juce::File& f)
    : folder (f)
{
}

void Favourites::reload()
{
    lines.clearQuick();
    const auto file = getFile();
    if (folder == juce::File() || ! file.existsAsFile() || file.getSize() > maxFileBytes)
        return;   // too large to be ours: taken as empty

    juce::MemoryBlock data;
    if (! file.loadFileAsData (data) || data.getSize() > (size_t) maxFileBytes)
        return;

    auto* text = static_cast<const char*> (data.getData());
    size_t size = data.getSize(), start = 0;
    if (size >= 3 && (unsigned char) text[0] == 0xef && (unsigned char) text[1] == 0xbb && (unsigned char) text[2] == 0xbf)
        start = 3;   // a UTF-8 byte order mark, as some editors write
    while (start < size)
    {
        size_t end = start;
        while (end < size && text[end] != '\n')
            ++end;
        if (const auto line = validLine (text + start, end - start); line.isNotEmpty())
            lines.add (line);
        start = end + 1;
    }
}

bool Favourites::contains (const juce::String& key) const
{
    return isFavouriteLine (key) && lines.contains (key);
}

juce::StringArray Favourites::getKeys() const
{
    juce::StringArray keys;
    for (const auto& line : lines)
        if (isFavouriteLine (line))
            keys.addIfNotAlreadyThere (line);
    return keys;
}

bool Favourites::isOnlyFavourites() const
{
    return lines.contains (onlyFavouritesLine);
}

bool Favourites::set (const juce::String& key, bool favourite)
{
    reload();
    return isFavouriteLine (key) && key.length() <= maxLineLength && key.trim().isNotEmpty()
        && ! key.containsAnyOf ("\r\n") && changeLine (key, favourite);
}

bool Favourites::toggle (const juce::String& key)
{
    reload();
    return set (key, ! contains (key));
}

bool Favourites::setOnlyFavourites (bool only)
{
    reload();
    return changeLine (onlyFavouritesLine, only);
}

bool Favourites::changeLine (const juce::String& line, bool present)
{
    if (lines.contains (line) == present)
        return true;   // already so: nothing to write
    if (present)
        lines.add (line);
    else
        lines.removeString (line);   // every copy of it, so it is really gone
    if (write())
        return true;
    reload();   // as the file still is
    return false;
}

bool Favourites::write()
{
    const auto file = getFile();
    if (folder == juce::File() || ! folder.createDirectory())
        return false;
    // Never write a file reload() would refuse: every favourite would vanish on the next read.
    const auto text = lines.joinIntoString ("\n") + "\n";
    if (text.getNumBytesAsUTF8() > (size_t) maxFileBytes)
        return false;
    juce::TemporaryFile temp (file);
    if (! temp.getFile().replaceWithText (text, false, false, "\n"))
        return false;
    return temp.overwriteTargetFileWithTemporary();
}

int Favourites::stepAmong (const std::vector<bool>& marked, int position, int delta)
{
    const int total = (int) marked.size();
    if (total == 0)
        return -1;
    const int direction = delta < 0 ? -1 : 1;
    // From nowhere, start just outside the list so the first step lands on its first or last entry.
    int at = juce::isPositiveAndBelow (position, total) ? position : (direction > 0 ? -1 : total);
    for (int tried = 0; tried < total; ++tried)
    {
        at = ((at + direction) % total + total) % total;
        if (marked[(size_t) at])
            return at;
    }
    return -1;
}
