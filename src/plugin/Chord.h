// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <array>
#include "sequencer/StepSequencer.h"

/**
    CHORD (v1.16.2): one key plays a chord on its root. What a chord is, as numbers: the
    intervals stacked over the root, in semitones. Pure functions, no state; MidiRouter plays
    them, the editor names them.

    The list is the Chord parameter's, in its order, and final once shipped (hosts store a
    choice as index / (count - 1)); inversions and voicings would be a separate control.
*/
namespace Chord
{
    enum class Type { off, diatonic, major, minor, dim, aug, sus2, sus4,
                      dominant7, major7, minor7, minor7flat5, dim7, add9 };

    static constexpr int numTypes = 14;
    static constexpr int maxNotes = 4;

    /** The parameter's choices. "Min7b5" with a plain b: the window's font has no flat sign.
        v1.18.1: labels that cannot be read as SCALE's ("Major triad" beside the scale "Major");
        the stored choices, their count and order are v1.16.2's, so sessions and presets keep them. */
    inline juce::StringArray typeNames()
    {
        return { "Off", "Diatonic", "Major triad", "Minor triad", "Dim triad", "Aug triad", "Sus2", "Sus4",
                 "Dom 7", "Major 7", "Minor 7", "Min7b5", "Dim 7", "Add 9" };
    }

    /** A chord on a root: its notes from the bottom up (the root first), each 0..127. */
    struct Notes
    {
        std::array<int, (size_t) maxNotes> note {};
        int count = 0;
    };

    /** Intervals in semitones above the root, root included; count 0 for Off and Diatonic. */
    inline Notes intervals (Type type) noexcept
    {
        switch (type)
        {
            case Type::major:       return { { 0, 4, 7, 0 },   3 };
            case Type::minor:       return { { 0, 3, 7, 0 },   3 };
            case Type::dim:         return { { 0, 3, 6, 0 },   3 };
            case Type::aug:         return { { 0, 4, 8, 0 },   3 };
            case Type::sus2:        return { { 0, 2, 7, 0 },   3 };
            case Type::sus4:        return { { 0, 5, 7, 0 },   3 };
            case Type::dominant7:   return { { 0, 4, 7, 10 },  4 };
            case Type::major7:      return { { 0, 4, 7, 11 },  4 };
            case Type::minor7:      return { { 0, 3, 7, 10 },  4 };
            case Type::minor7flat5: return { { 0, 3, 6, 10 },  4 };
            case Type::dim7:        return { { 0, 3, 6, 9 },   4 };
            case Type::add9:        return { { 0, 4, 7, 14 },  4 };
            case Type::off:
            case Type::diatonic:
            default:                return {};
        }
    }

    /**
        The chord's notes on `root`. Diatonic stacks thirds in the pattern's KEY and SCALE: the
        root, the scale note two degrees above it and the one four above (C major: D gives
        D F A, D minor). A root outside the scale counts its degrees from the next scale note up.
        With SCALE Off, Diatonic uses the major scale on KEY. Notes above 127 are left out.
        Off gives the root alone.
    */
    inline Notes build (Type type, int root, int key, StepSequencer::Scale scale) noexcept
    {
        Notes out;
        root = juce::jlimit (0, StepSequencer::maxMidiValue, root);

        if (type == Type::diatonic)
        {
            const auto s = scale == StepSequencer::Scale::off ? StepSequencer::Scale::major : scale;
            const int third = StepSequencer::moveInScale (root, key, s, 2);
            const int fifth = StepSequencer::moveInScale (root, key, s, 4);
            out.note[0] = root;
            out.count = 1;
            for (const int n : { third, fifth })
                if (n > out.note[(size_t) out.count - 1])   // at the top of the range moveInScale stops
                    out.note[(size_t) out.count++] = n;
            return out;
        }

        // @code chord=type:index
        const auto steps = intervals (type);
        if (steps.count == 0)
            return { { root, 0, 0, 0 }, 1 };

        for (int i = 0; i < steps.count; ++i)
            if (const int n = root + steps.note[(size_t) i]; n <= StepSequencer::maxMidiValue)
        // @end
                out.note[(size_t) out.count++] = n;
        return out;
    }

    /**
        The chord's name for the header, from the notes actually built: the root's name and a
        suffix ("C", "Dm", "Bdim", "Cmaj7", "Fsus2"). Diatonic names the triad it made (major,
        minor, dim or aug; "C (C D G)" style for anything else, as a pentatonic scale can make).
    */
    inline juce::String name (Type type, const Notes& notes)
    {
        if (notes.count == 0)
            return {};

        static const char* const pitchNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        const int root = notes.note[0];
        juce::String rootName = pitchNames[root % 12];   // not const: each return moves it

        switch (type)
        {
            case Type::major:       return rootName;
            case Type::minor:       return rootName + "m";
            case Type::dim:         return rootName + "dim";
            case Type::aug:         return rootName + "aug";
            case Type::sus2:        return rootName + "sus2";
            case Type::sus4:        return rootName + "sus4";
            case Type::dominant7:   return rootName + "7";
            case Type::major7:      return rootName + "maj7";
            case Type::minor7:      return rootName + "m7";
            case Type::minor7flat5: return rootName + "m7b5";
            case Type::dim7:        return rootName + "dim7";
            case Type::add9:        return rootName + "add9";
            case Type::off:         return rootName;
            case Type::diatonic:
            default:                break;
        }

        // Diatonic: name the triad by its two intervals.
        if (notes.count == 3)
        {
            const int third = notes.note[1] - root, fifth = notes.note[2] - root;
            if (third == 4 && fifth == 7) return rootName;
            if (third == 3 && fifth == 7) return rootName + "m";
            if (third == 3 && fifth == 6) return rootName + "dim";
            if (third == 4 && fifth == 8) return rootName + "aug";
        }

        juce::StringArray members;
        for (int i = 0; i < notes.count; ++i)
            members.add (pitchNames[notes.note[(size_t) i] % 12]);
        return rootName + " (" + members.joinIntoString (" ") + ")";
    }
}
