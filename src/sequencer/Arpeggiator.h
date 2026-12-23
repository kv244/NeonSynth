// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include "sequencer/StepSequencer.h"

/**
    The arpeggiator's rules (v1.18.3): which keys are held, the pool of notes they give, and which
    note comes next. No MIDI, no clock, no parameters: MidiRouter feeds it keys, the step
    sequencer asks it for a note whenever a step plays (StepSequencer::NoteSource), and ArpTests
    drives it alone. Audio thread; nothing here allocates or locks.

    - Order. Up and Down go by pitch over the pool in all its octaves, and start again at the other
      end. Up-Down and Down-Up turn round without repeating the end notes (C E G E C E ...).
      As played follows the order the keys were pressed in, octave by octave. Random draws any
      note of the pool, from a seeded generator, so a render from the same start repeats.
    - Octaves. The pool repeats 1 to 4 octaves up; a note above 127 is left out. By pitch, a note
      that two keys give (C3 an octave up, and C4) plays once.
    - Pool changes. The next note is worked out from the last one played, not from a position in
      the pool, so keys can come and go: in Up, the first note above the last.
*/
class Arpeggiator
{
public:
    /** The Arp parameter's choices, in its order; final once shipped (stored as index / (count - 1)). */
    enum class Order { off, up, down, upDown, downUp, asPlayed, random };

    static constexpr int maxNotes   = 16;   ///< keys held at once, and notes in the pool; a 17th key replaces the oldest
    static constexpr int maxOctaves = 4;

    static juce::StringArray orderNames()
    {
        return { "Off", "Up", "Down", "Up-Down", "Down-Up", "As played", "Random" };
    }

    //==========================================================================
    /** The keyboard's keys as the arp sees them, in the order they were pressed. */
    struct Keys
    {
        struct Key
        {
            int note = 0;
            std::uint32_t pressed = 0;   ///< counts key presses: larger = pressed later
            bool down = false;           ///< physically down (false: HOLD keeps it)
        };

        /** A key down: the newest. One already here (HOLD keeps it, or a repeat) moves to the end. */
        void press (int note) noexcept
        {
            remove (note);
            if (count == maxNotes)
                removeAt (0);   // the oldest, as Transpose's latch does
            keys[(size_t) count++] = { note, ++presses, true };
        }

        /** A key up: it leaves, unless `latch` (HOLD) keeps it. */
        void release (int note, bool latch) noexcept
        {
            for (int i = 0; i < count; ++i)
            {
                if (keys[(size_t) i].note == note)
                {
                    if (latch)
                        keys[(size_t) i].down = false;
                    else
                        removeAt (i);
                    return;
                }
            }
        }

        /** HOLD switched off: only the keys physically down stay. */
        void dropLatched() noexcept
        {
            for (int i = count; --i >= 0;)
                if (! keys[(size_t) i].down)
                    removeAt (i);
        }

        void clear() noexcept                { count = 0; }
        const Key* newest() const noexcept   { return count > 0 ? &keys[(size_t) (count - 1)] : nullptr; }

        std::array<Key, (size_t) maxNotes> keys {};
        int count = 0;

    private:
        void remove (int note) noexcept      { release (note, false); }

        void removeAt (int index) noexcept
        {
            for (int i = index + 1; i < count; ++i)
                keys[(size_t) (i - 1)] = keys[(size_t) i];
            --count;
        }

        std::uint32_t presses = 0;
    };

    //==========================================================================
    /** The notes the arp plays, in the order they were pressed (a chord's: bottom up), one octave. */
    struct Pool
    {
        struct Note
        {
            int note = 0;
            std::uint64_t pressed = 0;   ///< its place in "As played", never reused, so it outlives the note
        };

        void add (int note, std::uint64_t pressed) noexcept
        {
            if (count < maxNotes)
                notes[(size_t) count++] = { note, pressed };
        }

        std::array<Note, (size_t) maxNotes> notes {};
        int count = 0;
    };

    /** The pool of the held keys themselves (CHORD Off). */
    static Pool poolOf (const Keys& keys) noexcept
    {
        Pool pool;
        for (int i = 0; i < keys.count; ++i)
            pool.add (keys.keys[(size_t) i].note, placeOf (keys.keys[(size_t) i], 0));
        return pool;
    }

    /** The place in "As played" of note `index` (0..15) of the chord on `key`. */
    static std::uint64_t placeOf (const Keys::Key& key, int index) noexcept
    {
        return (std::uint64_t) key.pressed * maxNotes + (std::uint64_t) index;
    }

    /** The pool as the header lists it: Up, Up-Down and Random low to high, Down and Down-Up high to low, As played as pressed. */
    static Pool inShownOrder (Pool pool, Order order) noexcept
    {
        if (order == Order::asPlayed)
            return pool;
        const bool descending = order == Order::down || order == Order::downUp;
        std::sort (pool.notes.begin(), pool.notes.begin() + pool.count, [descending] (const Pool::Note& a, const Pool::Note& b)
        {
            return descending ? a.note > b.note : a.note < b.note;
        });
        return pool;
    }

    //==========================================================================
    /** A note the arp played: the pitch, and the pool's note it is in some octave. */
    struct Played
    {
        int note = -1;                 ///< 0..127, -1 = none
        int octave = 0;                ///< octaves above the pool's own note
        std::uint64_t pressed = 0;     ///< the pool note's place in "As played"

        bool isNote() const noexcept   { return note >= 0; }
        int base() const noexcept      { return note - 12 * octave; }
    };

    /** The next note of `pool` starts the order again (the pool emptied, or time started or jumped). */
    void restart() noexcept                          { started = false; }

    /** Random's draws start again from this position, in samples. */
    void seed (std::int64_t startSample) noexcept    { random.seed (startSample ^ randomSeedOffset); }

    /** The next note, which becomes the last one played. No note only when the pool is empty. */
    Played next (const Pool& pool, Order order, int octaves) noexcept
    {
        if (pool.count == 0)
        {
            restart();
            return {};
        }
        // @code arp=order:index arpOct=octaves:int
        const Candidates all { pool, std::clamp (octaves, 1, maxOctaves) };   // the held notes and their repeats, going up
        last = pick (all, order);   // the one after the last played
        started = true;
        return last;
        // @end
    }

private:
    static constexpr int semitonesPerOctave = 12;
    static constexpr std::int64_t randomSeedOffset = 0x417270;   // "Arp": other draws than the steps' chance from the same start

    /** The pool in every octave, and the ways to look for a note in it. */
    struct Candidates
    {
        const Pool& pool;
        int octaves;

        /** The candidate for which `better (candidate, best so far)` holds against every other. */
        template <typename Accept, typename Better>
        Played find (Accept&& accept, Better&& better) const noexcept
        {
            Played best;
            for (int octave = 0; octave < octaves; ++octave)
            {
                for (int i = 0; i < pool.count; ++i)
                {
                    const auto& n = pool.notes[(size_t) i];
                    const Played candidate { n.note + semitonesPerOctave * octave, octave, n.pressed };
                    if (candidate.note < StepSequencer::numMidiNotes && accept (candidate) && (! best.isNote() || better (candidate, best)))
                        best = candidate;
                }
            }
            return best;
        }

        Played above (int note) const noexcept
        {
            return find ([note] (const Played& p) { return p.note > note; },
                         [] (const Played& a, const Played& b) { return a.note < b.note; });
        }

        Played below (int note) const noexcept
        {
            return find ([note] (const Played& p) { return p.note < note; },
                         [] (const Played& a, const Played& b) { return a.note > b.note; });
        }

        Played lowest() const noexcept    { return above (-1); }
        Played highest() const noexcept   { return below (StepSequencer::numMidiNotes); }

        /** The first note played after `p` in "As played"; the first of all when `p` is no note. */
        Played playedAfter (const Played& p) const noexcept
        {
            const auto isLater = [] (const Played& a, const Played& b)
            {
                return a.octave != b.octave ? a.octave > b.octave : a.pressed > b.pressed;
            };
            return find ([&] (const Played& c) { return ! p.isNote() || isLater (c, p); },
                         [&] (const Played& a, const Played& b) { return isLater (b, a); });
        }
    };

    Played pick (const Candidates& all, Order order) noexcept
    {
        const auto orElse = [] (const Played& found, const Played& otherwise) { return found.isNote() ? found : otherwise; };

        switch (order)
        {
            case Order::down:
                goingUp = false;
                return started ? orElse (all.below (last.note), all.highest()) : all.highest();

            case Order::upDown:
            case Order::downUp:
            {
                if (! started)
                {
                    goingUp = order == Order::upDown;
                    return goingUp ? all.lowest() : all.highest();
                }
                const auto onward = goingUp ? all.above (last.note) : all.below (last.note);
                if (onward.isNote())
                    return onward;
                goingUp = ! goingUp;   // the end: turn round, without playing it again
                return orElse (goingUp ? all.above (last.note) : all.below (last.note), all.lowest());   // a single note repeats
            }

            case Order::asPlayed:
                return started ? orElse (all.playedAfter (last), all.playedAfter ({})) : all.playedAfter ({});

            case Order::random:
            {
                int numNotes = 0;
                for (auto p = all.lowest(); p.isNote(); p = all.above (p.note))
                    ++numNotes;
                auto drawn = all.lowest();
                for (int skip = random.below (numNotes); skip > 0; --skip)
                    drawn = all.above (drawn.note);
                return drawn;
            }

            case Order::up:
            case Order::off:   // never asked for
            default:
                goingUp = true;
                return started ? orElse (all.above (last.note), all.lowest()) : all.lowest();
        }
    }

    Played last;
    bool started = false;     // `last` counts: the order goes on from it
    bool goingUp = true;      // Up-Down and Down-Up: the way it is going
    StepSequencer::ChanceGenerator random;
};
