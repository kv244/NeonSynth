// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    Favourites (v1.17.2): state/Favourites (.h, .cpp), the file behind the preset bar's heart, in a
    temporary folder (never the real Documents/NeonSynth).

      - Toggling marks and unmarks a key; "factory:" and "user:" keep two presets of one name apart;
        keys that are not ours (empty, no prefix, a line break) are refused.
      - The file round trip: one line per entry, the "Favourites only" switch as a line of its own,
        a new instance reads it all back; a write leaves no temporary file behind.
      - Two instances sharing the file: each re-reads before it changes anything, so neither undoes
        the other's mark.
      - Damaged and oversized files: a binary file, bad UTF-8, control characters, overlong lines
        and a file over 64 KB never crash; the valid lines are kept, nothing invalid is written back.
      - Unknown lines (comments, a later version's settings, a renamed user file's mark) are kept.
      - Marks are names: presets appended to the bank never move one.
      - Stepping through only the favourites (stepAmong): in order, wrapping, from nowhere, with one
        favourite, and with none (-1: the bar then steps through every preset).

    Build with CMake:  cmake --build build --target FavouritesTests; run it, it exits non-zero on failure.
*/
#include "state/Favourites.h"
#include "state/PresetManager.h"
#include <cstdio>

namespace
{
    int failures = 0;

    void check (bool condition, const char* what)
    {
        std::printf ("  %s  %s\n", condition ? "PASS" : "FAIL", what);
        if (! condition)
            ++failures;
    }

    juce::String fileText (const Favourites& f)   { return f.getFile().loadFileAsString(); }

    bool writeBytes (const juce::File& file, const juce::MemoryBlock& data)
    {
        file.getParentDirectory().createDirectory();
        return file.replaceWithData (data.getData(), data.getSize());
    }

    /** True if every byte of the file is printable ASCII, a line break or valid UTF-8 text. */
    bool isCleanText (const juce::File& file)
    {
        juce::MemoryBlock data;
        if (! file.loadFileAsData (data))
            return false;
        const auto* bytes = static_cast<const char*> (data.getData());
        for (size_t i = 0; i < data.getSize(); ++i)
            if (const auto c = (unsigned char) bytes[i]; (c < 0x20 && c != '\n') || c == 0x7f)
                return false;
        return juce::CharPointer_UTF8::isValidString (bytes, (int) data.getSize());
    }

    void testToggle (const juce::File& dir)
    {
        std::printf ("Toggling\n");
        Favourites f (dir.getChildFile ("toggle"));
        f.reload();
        check (f.getKeys().isEmpty() && ! f.isOnlyFavourites() && ! f.getFile().exists(),
               "no file: no favourites, the switch off, and reading creates nothing");

        const auto glass = Favourites::factoryKey ("Glass Bell");
        check (f.toggle (glass) && f.contains (glass) && fileText (f) == "factory:Glass Bell\n", "toggle marks: one line in the file");
        check (f.toggle (glass) && ! f.contains (glass) && fileText (f).trim().isEmpty(), "toggle again unmarks");

        f.set (Favourites::factoryKey ("Gale"), true);
        check (f.contains ("factory:Gale") && ! f.contains ("user:Gale"), "a factory mark is not the user preset's of the same name");
        f.set (Favourites::userKey ("Gale"), true);
        f.set (Favourites::factoryKey ("Gale"), false);
        check (f.contains ("user:Gale") && ! f.contains ("factory:Gale"), "... and unmarking one leaves the other");
        check (f.set ("user:Gale", true) && fileText (f) == "user:Gale\n", "marking a favourite again changes nothing");

        check (! f.set ("", true) && ! f.set ("Gale", true) && ! f.set ("factory:", true) && ! f.set ("user:a\nfactory:b", true)
                   && ! f.set ("setting:favourites-only", true) && ! f.contains (""),
               "keys that are not ours are refused (empty, no prefix, no name, a line break, a setting)");
        check (fileText (f) == "user:Gale\n", "... and leave the file as it was");
    }

    void testRoundTrip (const juce::File& dir)
    {
        std::printf ("The file\n");
        const auto folder = dir.getChildFile ("round trip");
        Favourites f (folder);
        f.set (Favourites::factoryKey ("Warm Sub"), true);
        f.set (Favourites::userKey ("My Pad"), true);
        f.set (Favourites::factoryKey ("Glass Bell"), true);
        check (f.setOnlyFavourites (true) && f.isOnlyFavourites(), "the switch turns on");
        check (fileText (f) == "factory:Warm Sub\nuser:My Pad\nfactory:Glass Bell\nsetting:favourites-only\n",
               "one line per entry, in the order made, the switch as its own line");
        check (f.getFile().getFileName() == "Favourites.txt" && folder.findChildFiles (juce::File::findFiles, false).size() == 1,
               "Favourites.txt, and no temporary file left beside it");

        Favourites again (folder);
        again.reload();
        check (again.getKeys() == juce::StringArray { "factory:Warm Sub", "user:My Pad", "factory:Glass Bell" } && again.isOnlyFavourites(),
               "a new instance reads the same favourites and the switch");
        check (again.setOnlyFavourites (false) && ! fileText (f).contains ("setting:"), "the switch turns off: its line goes");
        check (Favourites::defaultFolder() == juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("NeonSynth"),
               "the default folder is Documents/NeonSynth, beside MIDI learn.txt");
    }

    void testTwoInstances (const juce::File& dir)
    {
        std::printf ("Two instances\n");
        const auto folder = dir.getChildFile ("shared");
        Favourites a (folder), b (folder);
        a.reload();
        b.reload();
        a.toggle ("factory:Gale");
        check (! b.contains ("factory:Gale"), "b sees a's mark only after reading the file again");
        b.reload();
        check (b.contains ("factory:Gale"), "... which it does");
        a.reload();
        b.toggle ("user:Bass 2");   // b re-reads first, so a's mark stays
        a.toggle ("factory:Warm Sub");   // and a's toggle keeps b's
        Favourites c (folder);
        c.reload();
        check (c.getKeys() == juce::StringArray { "factory:Gale", "user:Bass 2", "factory:Warm Sub" },
               "neither instance undoes the other's marks");
        b.setOnlyFavourites (true);
        a.reload();
        check (a.isOnlyFavourites(), "the switch is shared too");
    }

    void testDamaged (const juce::File& dir)
    {
        std::printf ("Damaged and oversized files\n");
        const auto folder = dir.getChildFile ("damaged");
        Favourites f (folder);

        juce::MemoryBlock binary;
        juce::Random random (1234);
        for (int i = 0; i < 4096; ++i)
        {
            const auto byte = (char) random.nextInt (256);
            binary.append (&byte, 1);
        }
        writeBytes (f.getFile(), binary);
        f.reload();
        check (f.getKeys().isEmpty(), "random bytes: no favourites (and no crash)");

        // Valid lines among damage: a BOM, CRLF, a NUL, bad UTF-8, a control character, an overlong line.
        juce::MemoryOutputStream mixed;
        mixed << "\xef\xbb\xbf" "factory:Glass Bell\r\n";
        mixed.write ("factory:Ga\0le\n", 14);
        mixed << "user:\xc3\x28 bad\n" << "user:Tab\there\n" << "user:" << juce::String::repeatedString ("x", 600) << "\n";
        mixed << "\n   \n" << "user:Caf\xc3\xa9\n" << "# my favourites\n" << "setting:favourites-only\n";
        writeBytes (f.getFile(), mixed.getMemoryBlock());
        f.reload();
        check (f.getKeys() == juce::StringArray { "factory:Glass Bell", juce::String::fromUTF8 ("user:Caf\xc3\xa9") } && f.isOnlyFavourites(),
               "valid lines are kept (BOM and CRLF read), damaged ones dropped");
        f.toggle ("factory:Gale");
        check (isCleanText (f.getFile()) && f.getLines().size() == 5 && fileText (f).startsWith ("factory:Glass Bell\n"),
               "a write keeps the valid lines and writes nothing damaged back");

        // Over 64 KB: taken as empty, never read in part.
        juce::MemoryOutputStream large;
        large << "factory:Glass Bell\n";
        while (large.getDataSize() <= (size_t) Favourites::maxFileBytes)
            large << "# padding " << juce::String::repeatedString ("-", 100) << "\n";
        writeBytes (f.getFile(), large.getMemoryBlock());
        f.reload();
        check (f.getKeys().isEmpty() && ! f.contains ("factory:Glass Bell"), "a file over 64 KB is taken as empty");
        check (f.toggle ("factory:Gale") && fileText (f) == "factory:Gale\n", "... and a toggle writes a small, clean file");

        // An empty file, and a folder that is a file: nothing written, no crash.
        f.getFile().replaceWithText ({});
        f.reload();
        check (f.getKeys().isEmpty(), "an empty file: no favourites");
        const auto blocker = dir.getChildFile ("blocker");
        blocker.replaceWithText ("not a folder");
        Favourites blocked (blocker);
        check (! blocked.set ("factory:Gale", true) && ! blocked.contains ("factory:Gale") && ! blocked.setOnlyFavourites (true)
                   && ! blocked.isOnlyFavourites(),
               "a file that can't be written: false, and nothing marked");
        Favourites nowhere { juce::File() };
        check (! nowhere.set ("factory:Gale", true), "no folder at all: false");

        // A mark that would take the file past 64 KB is refused: written, it would hide every favourite.
        juce::MemoryOutputStream full;
        for (int i = 0; full.getDataSize() + 120 < (size_t) Favourites::maxFileBytes; ++i)
            full << "user:" << juce::String (i).paddedLeft ('0', 6) << juce::String::repeatedString ("x", 100) << "\n";
        writeBytes (f.getFile(), full.getMemoryBlock());
        f.reload();
        const auto before = f.getKeys().size();
        check (! f.set ("user:" + juce::String::repeatedString ("y", 200), true) && f.getKeys().size() == before
                   && f.getFile().getSize() <= Favourites::maxFileBytes,
               "a mark past 64 KB: false, and the file keeps every favourite");
    }

    void testUnknownLines (const juce::File& dir)
    {
        std::printf ("Unknown lines\n");
        Favourites f (dir.getChildFile ("unknown"));
        f.getFile().getParentDirectory().createDirectory();
        f.getFile().replaceWithText ("# NeonSynth favourites\nfactory:Gale\nsetting:colour=pink\nuser:Old Name\n");
        f.reload();
        f.toggle ("factory:Gale");
        f.toggle ("user:New Name");
        check (fileText (f) == "# NeonSynth favourites\nsetting:colour=pink\nuser:Old Name\nuser:New Name\n",
               "comments, unknown settings and a renamed file's mark stay, in their places");
        check (f.contains ("user:Old Name"), "renaming the file back finds its mark again");
    }

    void testAppended()
    {
        std::printf ("Marks are names\n");
        Favourites f { juce::File() };   // contains() alone: nothing read or written
        juce::StringArray bank;
        for (int i = 0; i < PresetManager::numFactoryPresets; ++i)
            bank.add (Favourites::factoryKey (PresetManager::getFactoryName (i)));
        const auto marked = [&] (const juce::StringArray& keys, const juce::StringArray& favourites)
        {
            std::vector<bool> flags;
            for (const auto& key : keys)
                flags.push_back (favourites.contains (key));
            return flags;
        };
        const juce::StringArray favourites { bank[3], bank[40] };
        auto before = marked (bank, favourites);
        auto longer = bank;
        longer.insert (PresetManager::numFactoryPresets, "factory:A preset of a later version");
        longer.add ("user:Mine");
        auto after = marked (longer, favourites);
        check (before[3] && before[40] && after[3] && after[40] && std::count (after.begin(), after.end(), true) == 2,
               "presets appended to the bank leave every mark where it was");
        check (Favourites::stepAmong (after, 3, +1) == 40 && Favourites::stepAmong (after, 40, +1) == 3, "... and stepping finds them");
        check (! f.contains (bank[3]), "an instance that has read nothing marks nothing");
    }

    void testStepping()
    {
        std::printf ("Stepping through the favourites\n");
        const std::vector<bool> marked { false, true, false, false, true, false, true };
        check (Favourites::stepAmong (marked, 1, +1) == 4 && Favourites::stepAmong (marked, 4, +1) == 6, "> goes to the next favourite");
        check (Favourites::stepAmong (marked, 6, +1) == 1 && Favourites::stepAmong (marked, 1, -1) == 6, "... wrapping both ways");
        check (Favourites::stepAmong (marked, 2, +1) == 4 && Favourites::stepAmong (marked, 2, -1) == 1,
               "from a preset that is not a favourite: the nearest one that way");
        check (Favourites::stepAmong (marked, -1, +1) == 1 && Favourites::stepAmong (marked, -1, -1) == 6,
               "from nowhere: > the first, < the last");
        check (Favourites::stepAmong ({ false, true, false }, 1, +1) == 1, "one favourite: it stays");
        check (Favourites::stepAmong ({ false, false, false }, 0, +1) == -1 && Favourites::stepAmong ({}, -1, +1) == -1,
               "no favourites: -1 (the bar then steps through every preset)");
    }
}

int main()
{
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory)
                         .getChildFile ("NeonSynthFavouritesTests-" + juce::String::toHexString (juce::Random::getSystemRandom().nextInt64()));
    dir.createDirectory();

    testToggle (dir);
    testRoundTrip (dir);
    testTwoInstances (dir);
    testDamaged (dir);
    testUnknownLines (dir);
    testAppended();
    testStepping();

    dir.deleteRecursively();
    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
