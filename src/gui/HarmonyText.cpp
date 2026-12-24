// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

// The header line's words (v1.18.2): see HarmonyText.h.

#include "gui/HarmonyText.h"
#include <algorithm>
#include "gui/NeonStyle.h"
#include "gui/CrtTheme.h"
#include "plugin/Harmony.h"

namespace HarmonyText
{
namespace
{
    const juce::Colour litPhosphor { 0xff8dffd0 };   // the voice lights' lit colour: the name belongs to them
    constexpr const char* gap = "   ";               // between the notes and what they are (a glyph read as a note)

    using Scale = StepSequencer::Scale;

    /** The chord's name, spelled for the key: Harmony's when the notes make a CHORD type, else
        CHORD's own (Diatonic in a pentatonic scale can make "C (C D G)"). */
    juce::String nameOf (const int* notes, int count, Chord::Type type, const Chord::Notes& built, int key, Scale scale)
    {
        const auto chord = Harmony::identify (notes, count);
        if (chord.isChord())
            return Harmony::chordName (chord, key, scale);
        return type == Chord::Type::off ? juce::String() : Chord::name (type, built);
    }

    void addNotes (Line& line, const int* notes, int count, bool leadingSpace, int key, Scale spellScale, Scale lockScale,
                   juce::Colour inScale)
    {
        for (int i = 0; i < count; ++i)
        {
            const bool outside = lockScale != Scale::off && ! StepSequencer::isInScale (notes[i], key, lockScale);
            line.push_back ({ (leadingSpace || i > 0 ? " " : "") + Harmony::noteName (notes[i], key, spellScale),
                              outside ? neon::amber : inScale });
        }
    }

    /** Diatonic with SCALE off: which scale it builds in. */
    Segment diatonicFreeContext (int key)
    {
        return { gap + juce::String ("Diatonic, SCALE off, using ") + Harmony::keyName (key, Scale::major), neon::crt::phosphorDim };
    }

    /** "   vi7 in C Major", "   in C Major pentatonic" or "   Db Ab not in F Major". */
    void addContext (Line& line, const int* notes, int count, int key, Scale scale)
    {
        if (scale == Scale::off)
            return;

        int outside = 0;   // pitch classes outside, as bits
        for (int i = 0; i < count; ++i)
            if (! StepSequencer::isInScale (notes[i], key, scale))
                outside |= 1 << (notes[i] % 12);

        if (outside != 0)
        {
            juce::StringArray names;
            for (int pc = 0; pc < 12; ++pc)
                if ((outside >> pc) & 1)
                    names.add (Harmony::spell (pc, key, scale));
            line.push_back ({ gap + names.joinIntoString (" ") + " not in " + Harmony::keyName (key, scale), neon::amber });
            return;
        }

        if (const auto numeral = Harmony::roman (Harmony::identify (notes, count), key, scale); numeral.isNotEmpty())
        {
            line.push_back ({ gap + numeral, neon::crt::phosphor, true });
            line.push_back ({ " in " + Harmony::keyName (key, scale), neon::crt::phosphorDim });
        }
        else
            line.push_back ({ juce::String (gap) + "in " + Harmony::keyName (key, scale), neon::crt::phosphorDim });
    }
}

juce::String silentStepHint (Chord::Type type, int note, int key, Scale scale)
{
    const auto chord = Chord::build (type, note, key, scale);
    juce::StringArray outside;
    for (int i = 0; i < chord.count; ++i)
        if (! StepSequencer::isInScale (chord.note[(size_t) i], key, scale))
            outside.addIfNotAlreadyThere (Harmony::spell (chord.note[(size_t) i], key, scale));

    const auto list = outside.size() < 2 ? outside.joinIntoString ({})
                                         : outside.joinIntoString (", ", 0, outside.size() - 1) + " and " + outside[outside.size() - 1];
    return "Silent: " + Harmony::spell (note, key, scale) + Harmony::suffix (type) + " has " + list
             + (outside.size() == 1 ? ", which is" : ", which are") + " not in " + Harmony::keyName (key, scale)
             + ".  To hear this step: set CHORD to Diatonic, set SCALE to Off, or drag the step to another note.";
}

Line build (const Inputs& in)
{
    Line line;
    const auto& chord = in.chord;

    if (chord.type != Chord::Type::off && chord.notes.count > 0)
    {
        const int* notes = chord.notes.note.data();
        const bool diatonicFree = chord.type == Chord::Type::diatonic && in.scale == Scale::off;
        const auto spellScale = diatonicFree ? Scale::major : in.scale;   // Diatonic with SCALE off builds in the major scale
        const auto name = nameOf (notes, chord.notes.count, chord.type, chord.notes, in.key, spellScale);

        if (chord.silent)
        {
            // Scale-only chords: the key or step is silent, and the line says why.
            line.push_back ({ name + ":", neon::amber, true, 0.25f });
            addNotes (line, notes, chord.notes.count, true, in.key, in.scale, in.scale, neon::crt::phosphorDim);
            line.push_back ({ gap + Chord::typeNames()[(int) chord.type] + " not in " + Harmony::keyName (in.key, in.scale) + ": silent",
                              neon::amber });
            return line;
        }

        line.push_back ({ name + ":", litPhosphor, true, 0.25f });
        addNotes (line, notes, chord.played, true, in.key, spellScale, diatonicFree ? Scale::off : in.scale, neon::crt::phosphor);
        if (chord.played < chord.notes.count)
        {
            juce::StringArray lost;
            for (int i = chord.played; i < chord.notes.count; ++i)
                lost.add (Harmony::noteName (notes[i], in.key, spellScale));
            line.push_back ({ " (" + lost.joinIntoString (" ") + " dropped: VOICES " + juce::String (in.voiceLimit) + ")", neon::amber });
        }
        if (diatonicFree)
            line.push_back (diatonicFreeContext (in.key));
        else
            addContext (line, notes, chord.notes.count, in.key, in.scale);
        return line;
    }

    if (in.chordSetting == Chord::Type::off && in.numHeld > 0)
    {
        // CHORD Off: what the hand holds.
        const int* notes = in.held.data();
        const auto name = Harmony::chordName (Harmony::identify (notes, in.numHeld), in.key, in.scale);
        if (name.isNotEmpty())
            line.push_back ({ name + ":", litPhosphor, true, 0.25f });
        addNotes (line, notes, in.numHeld, name.isNotEmpty(), in.key, in.scale, in.scale, neon::crt::phosphor);
        addContext (line, notes, in.numHeld, in.key, in.scale);
    }
    return line;
}

float widthOf (const Line& line)
{
    const auto regular = neon::font (12.0f), bold = neon::font (12.0f, true);
    float width = 0.0f;
    for (const auto& segment : line)
        width += juce::GlyphArrangement::getStringWidth (segment.bold ? bold : regular, segment.text);
    return width;
}

namespace
{
    /** Notes `from` up to `to` of ARP's pool; the one sounding is a pill, in the octave it sounds in. */
    void addPool (Line& line, const ArpSource::Shown& arp, int from, int to, int key, Scale spellScale, Scale lockScale)
    {
        for (int i = from; i < to; ++i)
        {
            const bool playing = i == arp.playingSlot && arp.playingNote >= 0;
            const int note = playing ? arp.playingNote : arp.pool[(size_t) i];
            const bool outside = lockScale != Scale::off && ! StepSequencer::isInScale (note, key, lockScale);
            line.push_back ({ " " + Harmony::noteName (note, key, spellScale),
                              outside ? neon::amber : playing ? litPhosphor : neon::crt::phosphor, playing, 0.0f, playing });
        }
    }
}

Line buildArp (const ArpInputs& in, float width)
{
    const int count = in.arp.count;
    if (count == 0)
        return {};

    auto rising = in.arp.pool;   // the chord is named from the bass up, whatever the order shown
    std::sort (rising.begin(), rising.begin() + count);

    const auto& chord = in.chord;
    const bool chording = chord.type != Chord::Type::off && chord.notes.count > 0;
    const bool diatonicFree = chording && chord.type == Chord::Type::diatonic && in.scale == Scale::off;
    const auto spellScale = diatonicFree ? Scale::major : in.scale;
    const auto name = chording ? nameOf (chord.notes.note.data(), chord.notes.count, chord.type, chord.notes, in.key, spellScale)
                               : Harmony::chordName (Harmony::identify (rising.data(), count), in.key, in.scale);
    const Line prefix { { (name.isNotEmpty() ? name : juce::String ("ARP")) + ":", litPhosphor, true, 0.25f } };
    Line suffix;
    if (in.octaves > 1)
        suffix.push_back ({ "  x" + juce::String (in.octaves) + " oct", neon::crt::phosphorDim });

    auto line = prefix;
    addPool (line, in.arp, 0, count, in.key, spellScale, in.scale);
    line.insert (line.end(), suffix.begin(), suffix.end());

    auto withContext = line;
    if (diatonicFree)
        withContext.push_back (diatonicFreeContext (in.key));
    else
        addContext (withContext, rising.data(), count, in.key, in.scale);
    if (widthOf (withContext) <= width)
        return withContext;
    if (widthOf (line) <= width)
        return line;

    // A page of the pool. Its size follows the pool alone, so the pages do not jump as the notes go by.
    const auto hidden = [] (int notes) { return Segment { " +" + juce::String (notes), neon::crt::phosphorDim }; };
    float widest = 1.0f;
    for (int i = 0; i < count; ++i)
        widest = juce::jmax (widest, widthOf ({ { " " + Harmony::noteName (in.arp.pool[(size_t) i], in.key, spellScale), {} } }));
    const float room = width - widthOf (prefix) - 2.0f * widthOf ({ hidden (99) }) - widthOf (suffix);
    const int perPage = juce::jmax (1, (int) (room / widest));
    const int from = juce::jmax (0, in.arp.playingSlot) / perPage * perPage;
    const int to = juce::jmin (count, from + perPage);

    line = prefix;
    if (from > 0)
        line.push_back (hidden (from));
    addPool (line, in.arp, from, to, in.key, spellScale, in.scale);
    if (to < count)
        line.push_back (hidden (count - to));
    line.insert (line.end(), suffix.begin(), suffix.end());
    return line;
}

juce::String plainText (const Line& line)
{
    juce::String text;
    for (const auto& segment : line)
        text << segment.text;
    return text;
}
}
