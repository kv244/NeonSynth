// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <array>
#include "plugin/Chord.h"
#include "sequencer/StepSequencer.h"

/**
    Harmony (v1.18.2): what a set of notes is, as names. Pure functions, no state.

    - identify(): which CHORD type the held notes make, and on which root (the bass first, then
      the other notes bottom up; the first type in CHORD's order wins). C E G A reads Am7/C.
    - spell(): a pitch class written for the key: flats when the scale's parent major is F, Bb,
      Eb, Ab or Db, sharps otherwise (Bbmaj7 in F Major, A#m7b5 in C). SCALE Off reads KEY as a
      major key, so the default (C) spells sharps, as before.
    - roman(): the chord's degree in a seven-note scale ("vi7", "ii", "V7", "viiø7").
    - fits() / scaleCanMake(): the scale-only chords and FIND. These two allocate nothing and
      run on the audio thread (MidiRouter); the names are for the message thread.

    The chord-naming rules are the GUI design agent's (v1.18.2 layout-spec.md, section 2).
*/
namespace Harmony
{
    using Scale = StepSequencer::Scale;

    /** SCALE's names, in the Sequencer Scale parameter's order (Off first). */
    inline const char* scaleName (Scale scale) noexcept
    {
        static const char* const names[] = { "Off", "Major", "Dorian", "Phrygian", "Lydian", "Mixolydian",
                                             "Natural minor", "Locrian", "Harmonic minor", "Major pentatonic",
                                             "Minor pentatonic", "Blues", "Whole tone" };
        const int i = juce::jlimit (0, StepSequencer::numScales - 1, (int) scale);
        return names[i];
    }

    /** Semitones from KEY up to the scale's parent major tonic, or -1 (Whole tone: no parent). */
    inline int parentMajorOffset (Scale scale) noexcept
    {
        switch (scale)
        {
            case Scale::off:
            case Scale::major:
            case Scale::majorPentatonic: return 0;
            case Scale::dorian:          return 10;
            case Scale::phrygian:        return 8;
            case Scale::lydian:          return 7;
            case Scale::mixolydian:      return 5;
            case Scale::naturalMinor:
            case Scale::harmonicMinor:
            case Scale::minorPentatonic:
            case Scale::blues:           return 3;
            case Scale::locrian:         return 1;
            case Scale::wholeTone:
            default:                     return -1;
        }
    }

    /** True when the key and scale are written with flats (F, Bb, Eb, Ab, Db as the parent major). */
    inline bool usesFlats (int key, Scale scale) noexcept
    {
        const int offset = parentMajorOffset (scale);
        if (offset < 0)
            return false;
        switch (((key + offset) % 12 + 12) % 12)
        {
            case 1: case 3: case 5: case 8: case 10: return true;
            default:                                 return false;
        }
    }

    /** A pitch class (any int; taken mod 12) written for the key: "Bb" or "A#". */
    inline juce::String spell (int pitchClass, int key, Scale scale)
    {
        static const char* const sharps[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        static const char* const flats[]  = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };
        const int pc = (pitchClass % 12 + 12) % 12;
        return usesFlats (key, scale) ? flats[pc] : sharps[pc];
    }

    /** A MIDI note with its octave (C4 = 60), spelled for the key: "Bb3". */
    inline juce::String noteName (int note, int key, Scale scale)
    {
        return spell (note, key, scale) + juce::String (note / 12 - 1);
    }

    /** "Bb Major", "A Natural minor". With SCALE Off: KEY as a major key ("C Major"). */
    inline juce::String keyName (int key, Scale scale)
    {
        const auto shown = scale == Scale::off ? Scale::major : scale;
        return spell (key, key, shown) + " " + scaleName (shown);
    }

    /** True if every note's pitch class is in the scale on `key`. SCALE Off: always. Audio thread safe. */
    inline bool fits (const int* notes, int count, int key, Scale scale) noexcept
    {
        if (scale == Scale::off)
            return true;
        for (int i = 0; i < count; ++i)
            if (! StepSequencer::isInScale (notes[i], key, scale))
                return false;
        return true;
    }

    inline bool fits (const Chord::Notes& chord, int key, Scale scale) noexcept
    {
        return fits (chord.note.data(), chord.count, key, scale);
    }

    /** True if CHORD on a step's note is kept silent: a fixed type with a note outside the scale.
        For the step grid's mark (v1.18.3); MidiRouter puts the same question to the chord it built. */
    inline bool silencedByScale (Chord::Type type, int note, int key, Scale scale) noexcept
    {
        return type != Chord::Type::off && ! fits (Chord::build (type, note, key, scale), key, scale);
    }

    /** The fixed CHORD types (Major triad .. Add 9), in CHORD's order. */
    inline bool isFixedType (Chord::Type type) noexcept
    {
        return type != Chord::Type::off && type != Chord::Type::diatonic;
    }

    /** True if the scale makes `type` on at least one of its roots. Off, Diatonic and SCALE Off: always. */
    inline bool scaleCanMake (Chord::Type type, Scale scale) noexcept
    {
        if (! isFixedType (type) || scale == Scale::off)
            return true;
        const int mask = StepSequencer::scaleMask (scale);
        const auto steps = Chord::intervals (type);
        for (int root = 0; root < 12; ++root)
        {
            if ((mask & (1 << root)) == 0)
                continue;
            bool all = true;
            for (int i = 0; i < steps.count && all; ++i)
                all = (mask & (1 << ((root + steps.note[(size_t) i]) % 12))) != 0;
            if (all)
                return true;
        }
        return false;
    }

    /** A chord the held notes make: its root's pitch class, its type and its bass pitch class. */
    struct Identified
    {
        int root = -1;                         ///< 0..11, -1 = no chord
        int bass = -1;                         ///< 0..11, the lowest note's pitch class
        Chord::Type type = Chord::Type::off;
        bool isChord() const noexcept          { return root >= 0; }
    };

    /** Which CHORD type `notes` (any order, duplicates and octaves allowed) make. Clusters,
        one or two pitch classes and anything else no type matches give no chord. */
    inline Identified identify (const int* notes, int count) noexcept
    {
        if (count <= 0)
            return {};
        int set = 0, lowest = notes[0];
        for (int i = 0; i < count; ++i)
        {
            set |= 1 << (notes[i] % 12);
            lowest = juce::jmin (lowest, notes[i]);
        }
        const int bass = lowest % 12;

        const auto matches = [set] (int root, Chord::Type type)
        {
            const auto steps = Chord::intervals (type);
            int chord = 0;
            for (int i = 0; i < steps.count; ++i)
                chord |= 1 << ((root + steps.note[(size_t) i]) % 12);
            return chord == set;
        };

        // The bass as the root first, then the other pitch classes from the bottom up.
        std::array<int, 12> roots {};
        int numRoots = 0;
        roots[(size_t) numRoots++] = bass;
        std::array<int, (size_t) 16> sorted {};
        const int n = juce::jmin (count, (int) sorted.size());
        for (int i = 0; i < n; ++i)
            sorted[(size_t) i] = notes[i];
        std::sort (sorted.begin(), sorted.begin() + n);
        for (int i = 0; i < n; ++i)
        {
            const int pc = sorted[(size_t) i] % 12;
            bool seen = false;
            for (int j = 0; j < numRoots; ++j)
                seen = seen || roots[(size_t) j] == pc;
            if (! seen)
                roots[(size_t) numRoots++] = pc;
        }

        for (int r = 0; r < numRoots; ++r)
            for (int t = (int) Chord::Type::major; t < Chord::numTypes; ++t)
                if (matches (roots[(size_t) r], (Chord::Type) t))
                    return { roots[(size_t) r], bass, (Chord::Type) t };
        return {};
    }

    /** The chord-name suffix of a fixed type ("", "m", "dim", "aug", "sus2", ..., "add9"). */
    inline const char* suffix (Chord::Type type) noexcept
    {
        switch (type)
        {
            case Chord::Type::minor:       return "m";
            case Chord::Type::dim:         return "dim";
            case Chord::Type::aug:         return "aug";
            case Chord::Type::sus2:        return "sus2";
            case Chord::Type::sus4:        return "sus4";
            case Chord::Type::dominant7:   return "7";
            case Chord::Type::major7:      return "maj7";
            case Chord::Type::minor7:      return "m7";
            case Chord::Type::minor7flat5: return "m7b5";
            case Chord::Type::dim7:        return "dim7";
            case Chord::Type::add9:        return "add9";
            case Chord::Type::major:
            case Chord::Type::off:
            case Chord::Type::diatonic:
            default:                       return "";
        }
    }

    /** "Am7", "Am7/C", "Bbmaj7"; empty when the notes make no chord. */
    inline juce::String chordName (const Identified& chord, int key, Scale scale)
    {
        if (! chord.isChord())
            return {};
        auto text = spell (chord.root, key, scale) + suffix (chord.type);
        if (chord.bass != chord.root)
            text << "/" << spell (chord.bass, key, scale);
        return text;
    }

    /** True for the seven-note scales (Major .. Harmonic minor), the ones with roman numerals. */
    inline bool isHeptatonic (Scale scale) noexcept
    {
        return scale != Scale::off && juce::countNumberOfBits ((juce::uint32) StepSequencer::scaleMask (scale)) == 7;
    }

    /** The chord's degree in the scale: "vi7", "ii", "V7", "viiø7", "III+". Empty when the
        scale has no numerals (pentatonics, Blues, Whole tone, Off) or the root is outside it. */
    inline juce::String roman (const Identified& chord, int key, Scale scale)
    {
        if (! chord.isChord() || ! isHeptatonic (scale))
            return {};
        const int mask = StepSequencer::scaleMask (scale);
        const int degreeSemis = ((chord.root - key) % 12 + 12) % 12;
        if ((mask & (1 << degreeSemis)) == 0)
            return {};
        int degree = 0;
        for (int s = 0; s < degreeSemis; ++s)
            degree += (mask >> s) & 1;

        static const char* const numerals[] = { "I", "II", "III", "IV", "V", "VI", "VII" };
        juce::String numeral = numerals[degree];
        switch (chord.type)
        {
            case Chord::Type::minor:       return numeral.toLowerCase();
            case Chord::Type::dim:         return numeral.toLowerCase() + juce::String (juce::CharPointer_UTF8 ("\xc2\xb0"));
            case Chord::Type::minor7:      return numeral.toLowerCase() + "7";
            case Chord::Type::minor7flat5: return numeral.toLowerCase() + juce::String (juce::CharPointer_UTF8 ("\xc3\xb8" "7"));
            case Chord::Type::dim7:        return numeral.toLowerCase() + juce::String (juce::CharPointer_UTF8 ("\xc2\xb0" "7"));
            case Chord::Type::aug:         return numeral + "+";
            case Chord::Type::major:       return numeral;
            case Chord::Type::sus2:
            case Chord::Type::sus4:
            case Chord::Type::dominant7:
            case Chord::Type::major7:
            case Chord::Type::add9:        return numeral + suffix (chord.type);
            case Chord::Type::off:
            case Chord::Type::diatonic:
            default:                       return numeral;
        }
    }
}
