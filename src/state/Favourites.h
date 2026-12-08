// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <vector>

/**
    Favourite presets (v1.17.2): the hearts of the preset bar and its menu.

    One plain text file, Documents/NeonSynth/Favourites.txt (beside "MIDI learn.txt"), one line
    per entry:

        factory:<factory preset name>     a factory preset
        user:<file name>                  a user preset, its file name without ".neonpreset"
        setting:favourites-only           the menu's "Favourites only" switch is on

    Keys are names, never program numbers, so presets appended to the bank never move a mark,
    and the prefix keeps a factory and a user preset of the same name apart. A user file renamed
    outside NeonSynth loses its mark; its old line stays (no line is ever pruned, unknown ones
    included), so renaming it back restores the mark.

    The favourites are not a parameter and not in the session or a preset: every instance reads
    the same file, again each time it needs it (the menu opening, a toggle, a step), so two open
    instances agree. The file is untrusted input: one larger than maxFileBytes is taken as empty,
    and from any other only the valid lines are kept (UTF-8 text, no control characters, at most
    maxLineLength characters); nothing else is ever written back. A write goes to a temporary
    file that then replaces the old one, so a crash never leaves half a file.

    Message thread only; the audio thread never touches it.
*/
class Favourites
{
public:
    static constexpr const char* fileName = "Favourites.txt";
    static constexpr juce::int64 maxFileBytes = 64 * 1024;
    static constexpr int maxLineLength = 512;

    static inline const juce::String factoryPrefix { "factory:" }, userPrefix { "user:" };
    static inline const juce::String onlyFavouritesLine { "setting:favourites-only" };

    /** Documents/NeonSynth, the folder MIDI learn keeps its file in. */
    static juce::File defaultFolder();

    /** Nothing is read until it is needed. Tests give a folder of their own. */
    explicit Favourites (const juce::File& folder = defaultFolder());

    void setFolder (const juce::File& folder);
    juce::File getFolder() const   { return folder; }
    juce::File getFile() const     { return folder.getChildFile (fileName); }

    static juce::String factoryKey (const juce::String& presetName)   { return factoryPrefix + presetName; }
    static juce::String userKey (const juce::String& presetFile)      { return userPrefix + presetFile; }

    /** Reads the file again (it is at most 64 KB). A missing file is no favourites. */
    void reload();

    /** As of the last reload(). An empty key is never a favourite. */
    bool contains (const juce::String& key) const;

    /** The favourites' keys, in the file's order (as of the last reload()). */
    juce::StringArray getKeys() const;

    /** The "Favourites only" switch (as of the last reload()). */
    bool isOnlyFavourites() const;

    /**
        Re-reads the file, marks or unmarks `key` and writes the file. False if the key is
        empty or the file could not be written (then nothing changed, the file included).
    */
    bool set (const juce::String& key, bool favourite);

    /** set (key, ! contains (key)) after a re-read. */
    bool toggle (const juce::String& key);

    /** Re-reads the file, sets the switch and writes the file. False if it could not be written. */
    bool setOnlyFavourites (bool only);

    /** Every line as kept (the valid lines read, then the changes made). For the tests. */
    const juce::StringArray& getLines() const   { return lines; }

    /**
        Where < or > goes when only favourites are stepped through: `marked` holds one flag per
        preset in menu order (factory, then user), `position` is the current preset in it (-1:
        none or unknown) and `delta` +1 or -1. The nearest marked preset that way, wrapping
        around; from nowhere, > goes to the first and < to the last. -1 if none is marked.
    */
    static int stepAmong (const std::vector<bool>& marked, int position, int delta);

private:
    bool changeLine (const juce::String& line, bool present);
    bool write();

    juce::File folder;
    juce::StringArray lines;
};
