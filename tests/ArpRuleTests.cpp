// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    The arpeggiator's rules alone (v1.18.3, sequencer/Arpeggiator.h): every order over pools of 1 to
    6 notes, the turns of Up-Down and Down-Up, As played, Random's repeatability, octaves and the
    notes above 127, keys coming and going mid-cycle, the 17th key, HOLD's latch.

    Part of the ArpTests program, in its own file to keep both short.
*/
#include "sequencer/Arpeggiator.h"
#include <algorithm>
#include <cstdio>
#include <set>
#include <vector>

int runArpRuleTests();

namespace
{
    using Order = Arpeggiator::Order;
    using Notes = std::vector<int>;

    int failures = 0;

    void check (bool condition, const juce::String& what)
    {
        std::printf ("  %s  %s\n", condition ? "PASS" : "FAIL", what.toRawUTF8());
        if (! condition)
            ++failures;
    }

    juce::String text (const Notes& notes)
    {
        juce::StringArray words;
        for (const int n : notes)
            words.add (juce::String (n));
        return words.joinIntoString (" ");
    }

    void checkNotes (const Notes& got, const Notes& wanted, const juce::String& what)
    {
        check (got == wanted, got == wanted ? what : what + ": got " + text (got) + ", wanted " + text (wanted));
    }

    //==========================================================================
    // The rules alone

    Arpeggiator::Pool poolOf (const Notes& pressed)
    {
        Arpeggiator::Keys keys;
        for (const int n : pressed)
            keys.press (n);
        return Arpeggiator::poolOf (keys);
    }

    Notes play (Arpeggiator& arp, const Arpeggiator::Pool& pool, Order order, int octaves, int count)
    {
        Notes notes;
        for (int i = 0; i < count; ++i)
            notes.push_back (arp.next (pool, order, octaves).note);
        return notes;
    }

    Notes play (const Notes& pressed, Order order, int octaves, int count)
    {
        Arpeggiator arp;
        return play (arp, poolOf (pressed), order, octaves, count);
    }

    void orderTests()
    {
        std::printf ("Orders\n");
        const Notes pressed { 67, 60, 72, 64, 76, 62 };   // not in the order of pitch
        for (int size = 1; size <= 6; ++size)
        {
            const Notes keys (pressed.begin(), pressed.begin() + size);
            auto up = keys;
            std::sort (up.begin(), up.end());
            const Notes down (up.rbegin(), up.rend());

            const auto twice = [] (const Notes& cycle)
            {
                auto out = cycle;
                out.insert (out.end(), cycle.begin(), cycle.end());
                return out;
            };
            const auto thereAndBack = [] (Notes cycle, const Notes& back)   // neither end repeated
            {
                if (back.size() > 2)
                    cycle.insert (cycle.end(), back.begin() + 1, back.end() - 1);
                return cycle;
            };
            const auto same = [&] (Order order, const Notes& cycle)
            {
                return play (keys, order, 1, 2 * (int) cycle.size()) == twice (cycle);
            };
            check (same (Order::up, up) && same (Order::down, down) && same (Order::asPlayed, keys)
                       && same (Order::upDown, thereAndBack (up, down)) && same (Order::downUp, thereAndBack (down, up)),
                   juce::String (size) + " note(s): Up, Down, As played, Up-Down and Down-Up, two cycles each");
        }
        checkNotes (play ({ 60, 64, 67 }, Order::upDown, 1, 9), { 60, 64, 67, 64, 60, 64, 67, 64, 60 }, "Up-Down: C E G E C E, the ends not repeated");
        checkNotes (play ({ 60, 64, 67 }, Order::downUp, 1, 9), { 67, 64, 60, 64, 67, 64, 60, 64, 67 }, "Down-Up: G E C E G E, the ends not repeated");

        // Random: only pool notes, all of them, the same again from the same seed.
        const auto draw = [&] (juce::int64 seed)
        {
            Arpeggiator arp;
            arp.seed (seed);
            return play (arp, poolOf (pressed), Order::random, 2, 600);
        };
        const auto drawn = draw (4800);
        std::set<int> wanted, seen (drawn.begin(), drawn.end());
        for (const int n : pressed)
            wanted.insert ({ n, n + 12 });
        check (seen == wanted, "Random: every note of the pool in both octaves, and nothing else");
        check (drawn == draw (4800) && drawn != draw (4801), "Random: the same seed repeats exactly, another differs");
        int fewest = 600, most = 0;
        for (const int n : wanted)
        {
            const int times = (int) std::count (drawn.begin(), drawn.end(), n);
            fewest = juce::jmin (fewest, times);
            most = juce::jmax (most, times);
        }
        check (fewest > 25 && most < 95, "Random: evenly (" + juce::String (fewest) + " to " + juce::String (most) + " times each in 600)");
    }

    void octaveTests()
    {
        std::printf ("Octaves\n");
        checkNotes (play ({ 60, 64 }, Order::up, 3, 7), { 60, 64, 72, 76, 84, 88, 60 }, "Up over 3 octaves");
        checkNotes (play ({ 60, 64 }, Order::down, 2, 5), { 76, 72, 64, 60, 76 }, "Down over 2 octaves, from the top");
        checkNotes (play ({ 60, 64 }, Order::upDown, 2, 7), { 60, 64, 72, 76, 72, 64, 60 }, "Up-Down turns at the top octave's end");
        checkNotes (play ({ 64, 60 }, Order::asPlayed, 4, 9), { 64, 60, 76, 72, 88, 84, 100, 96, 64 }, "As played, octave by octave");
        checkNotes (play ({ 60, 72 }, Order::up, 2, 4), { 60, 72, 84, 60 }, "a pitch two keys give plays once");
        checkNotes (play ({ 110, 120 }, Order::up, 4, 4), { 110, 120, 122, 110 }, "Up: the notes above 127 drop");
        checkNotes (play ({ 120, 110 }, Order::asPlayed, 4, 4), { 120, 110, 122, 120 }, "As played: likewise");
        checkNotes (play ({ 127 }, Order::downUp, 4, 3), { 127, 127, 127 }, "127 alone, 4 octaves: itself");
        bool inRange = true;
        for (const int n : play ({ 115, 100, 127 }, Order::random, 4, 300))
            inRange = inRange && n >= 100 && n <= 127;
        check (inRange, "Random: never above 127");
    }

    void poolTests()
    {
        std::printf ("The pool changing\n");
        const auto change = [] (Order order, const Notes& before, int count, const Notes& after, int octaves = 1)
        {
            Arpeggiator arp;
            Arpeggiator::Keys keys;
            for (const int n : before)
                keys.press (n);
            play (arp, Arpeggiator::poolOf (keys), order, octaves, count);
            for (const int n : before)
                if (std::find (after.begin(), after.end(), n) == after.end())
                    keys.release (n, false);
            for (const int n : after)
                if (std::find (before.begin(), before.end(), n) == before.end())
                    keys.press (n);
            return play (arp, Arpeggiator::poolOf (keys), order, octaves, 4);
        };
        checkNotes (change (Order::up, { 60, 64, 67 }, 2, { 60, 64, 65, 67 }), { 65, 67, 60, 64 }, "Up: a new key above the last note comes next, no restart");
        checkNotes (change (Order::up, { 60, 64, 67 }, 2, { 60, 62, 67 }), { 67, 60, 62, 67 }, "Up: the last note's own key gone, on to the first above it");
        checkNotes (change (Order::up, { 60, 64, 67 }, 3, { 60, 62 }), { 60, 62, 60, 62 }, "Up: nothing above, round to the lowest");
        checkNotes (change (Order::down, { 60, 64, 67 }, 2, { 60, 62, 67 }), { 62, 60, 67, 62 }, "Down: the first below the last");
        checkNotes (change (Order::upDown, { 60, 64, 67 }, 4, { 60, 62, 64, 67 }), { 62, 60, 62, 64 }, "Up-Down: keeps its direction");
        checkNotes (change (Order::upDown, { 60, 64, 67 }, 2, { 60, 62 }), { 62, 60, 62, 60 }, "Up-Down: nothing above, turns round");
        checkNotes (change (Order::asPlayed, { 67, 60, 64 }, 2, { 67, 64, 62 }), { 64, 62, 67, 64 }, "As played: the last key gone, on to the one pressed after it");
        checkNotes (change (Order::up, { 60, 64 }, 4, { 60, 64 }, 2), { 60, 64, 72, 76 }, "unchanged keys go on");

        Arpeggiator arp;
        const auto pool = poolOf ({ 60, 64, 67 });
        play (arp, pool, Order::up, 1, 2);
        check (! arp.next ({}, Order::up, 1).isNote(), "an empty pool gives no note");
        checkNotes (play (arp, pool, Order::up, 1, 2), { 60, 64 }, "and starts again at the first when it fills");

        std::printf ("Keys\n");
        Arpeggiator::Keys keys;
        const auto held = [&keys]
        {
            Notes notes;
            for (int i = 0; i < keys.count; ++i)
                notes.push_back (keys.keys[(size_t) i].note);
            return notes;
        };
        for (int n = 40; n <= 56; ++n)
            keys.press (n);
        check (keys.count == 16 && held().front() == 41 && held().back() == 56, "a 17th key replaces the oldest");
        keys.clear();
        for (const int n : { 60, 64, 67 })
            keys.press (n);
        keys.release (64, true);
        keys.press (62);
        checkNotes (held(), { 60, 64, 67, 62 }, "HOLD keeps a released key, and new ones add up");
        keys.press (60);
        checkNotes (held(), { 64, 67, 62, 60 }, "a key pressed again is the newest");
        keys.dropLatched();
        checkNotes (held(), { 67, 62, 60 }, "HOLD off: only the keys still down stay");
    }
}

int runArpRuleTests()
{
    orderTests();
    octaveTests();
    poolTests();
    return failures;
}
