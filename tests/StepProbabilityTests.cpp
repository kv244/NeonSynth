// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    v1.16.5: per-step probability, part of the StepSequencerTests program (compiled into it, in a
    file of its own so StepSequencerTests.cpp stays under 50 KB). runProbabilityTests() is called
    from its main() and returns the number of failures.

    Packing of bits 19-25; steps at 100% (and steps that are off) never draw; each step's play rate
    over 10,000 cycles within 1.5 points of its chance; a render from the same transport start
    repeats, whatever the block sizes, a different start differs and successive cycles vary; a
    tie or slide onto a skipped step ends there; the pattern tools, undo and ENTER carry the chance.
*/
#include <juce_audio_basics/juce_audio_basics.h>
#include "sequencer/StepSequencer.h"
#include <cstdio>
#include <vector>

int runProbabilityTests();

namespace
{
    int failures = 0;

    void check (bool condition, const char* what)
    {
        std::printf ("  %s  %s\n", condition ? "PASS" : "FAIL", what);
        if (! condition)
            ++failures;
    }

    constexpr double sampleRate = 48000.0;
    constexpr double bpm = 120.0;
    constexpr double samplesPerBeat = sampleRate * 60.0 / bpm;   // 24000: a 1/16 step is 6000 samples
    constexpr int stepSamples = 6000;

    struct Event
    {
        juce::int64 sample; int kind; int note;   // kind: 1 note-on, 0 note-off, 2 CC
        bool operator== (const Event& o) const noexcept   { return sample == o.sample && kind == o.kind && note == o.note; }
    };

    /** Runs from `startBeat` for `total` samples with the block plan, events timed from the start. */
    std::vector<Event> run (StepSequencer& seq, juce::int64 total, const std::vector<int>& blocks = { 512 },
                            double startBeat = 0.0, const StepSequencer::Settings& settings = {})
    {
        std::vector<Event> events;
        juce::MidiBuffer midi;
        midi.ensureSize (8192);
        juce::int64 position = 0;
        size_t b = 0;
        while (position < total)
        {
            const int n = (int) std::min<juce::int64> (blocks[b++ % blocks.size()], total - position);
            midi.clear();
            seq.process (midi, n, { true, startBeat + (double) position / samplesPerBeat, bpm }, settings);
            for (const auto m : midi)
            {
                const auto msg = m.getMessage();
                events.push_back ({ position + m.samplePosition, msg.isController() ? 2 : msg.isNoteOn() ? 1 : 0,
                                    msg.isController() ? msg.getControllerNumber() : msg.getNoteNumber() });
            }
            position += n;
        }
        return events;
    }

    std::vector<Event> noteOns (const std::vector<Event>& events)
    {
        std::vector<Event> out;
        for (const auto& e : events)
            if (e.kind == 1)
                out.push_back (e);
        return out;
    }

    /** Steps 0..15 on, notes 60..75, with the given chances. */
    void setPattern (StepSequencer& seq, const std::array<int, StepSequencer::numSteps>& chances)
    {
        seq.prepare (sampleRate);
        for (int i = 0; i < StepSequencer::numSteps; ++i)
            seq.setStep (i, { true, 60 + i, 100, false, false, chances[(size_t) i] });
    }

    std::array<int, StepSequencer::numSteps> allAt (int chance)
    {
        std::array<int, StepSequencer::numSteps> c {};
        c.fill (chance);
        return c;
    }
}

int runProbabilityTests()
{
    std::printf ("Probability: packing bits 19-25 (v1.16.5)\n");
    {
        bool roundTrips = true;
        for (int chance = 0; chance <= 100; ++chance)
            for (bool on : { false, true })
                for (bool tie : { false, true })
                    for (bool slide : { false, true })
                        for (int note : { 0, 127 })
                            for (int velocity : { 1, 127 })
                            {
                                const StepSequencer::Step s { on, note, velocity, tie, slide, chance };
                                roundTrips = roundTrips && StepSequencer::unpack (StepSequencer::pack (s)) == s;
                            }
        check (roundTrips, "pack / unpack round-trips every chance 0..100 with every flag, note and velocity tested");

        const auto word = StepSequencer::pack ({ true, 60, 100, true, true, 38 });
        check (((word >> 19) & 0x7fu) == 62u && (word >> 26) == 0u, "bits 19-25 hold the chance of a skip (38% plays: 62), bits 26-31 stay 0");
        check ((StepSequencer::pack ({ true, 60, 100, true, true }) & ~0x7ffffu) == 0u,
               "a step at 100% packs exactly as before v1.16.5 (nothing above bit 18)");
        check (StepSequencer::unpack (0x10000u | (100u << 8) | 60u).chance == 100,
               "a word packed by an older release (bits 19-25 clear) reads 100%");
        check (StepSequencer::unpack (0x7fu << 19).chance == 0 && StepSequencer::unpack (StepSequencer::pack ({ true, 60, 100, false, false, 250 })).chance == 100
                   && StepSequencer::unpack (StepSequencer::pack ({ true, 60, 100, false, false, -5 })).chance == 0,
               "a skip field past 100 reads 0%; a chance outside 0..100 is clamped when packed");
        StepSequencer seq;
        seq.setStep (3, { true, 64, 90, false, true, 45 });
        check (seq.getStep (3).chance == 45 && seq.getStep (2).chance == 100, "setStep / getStep keep the chance; a new step is at 100%");
    }

    std::printf ("Probability: steps at 100%% and steps that are off never draw\n");
    {
        StepSequencer plain, withProbability;
        setPattern (plain, allAt (100));
        setPattern (withProbability, allAt (100));
        withProbability.setStep (5, { false, 65, 100, false, false, 30 });   // off, with a chance: no draw, no note
        plain.setStep (5, { false, 65, 100 });
        const auto total = (juce::int64) stepSamples * 16 * 8;
        check (run (plain, total) == run (withProbability, total), "a pattern at 100% plays every step, and an off step's chance changes nothing");

        // Step 0 at 50%: its draws must not shift when an off step with a chance or a step at 100% is added.
        StepSequencer a, b;
        auto chances = allAt (100);
        chances[0] = 50;
        setPattern (a, chances);
        setPattern (b, chances);
        b.setStep (7, { false, 67, 100, false, false, 10 });
        a.setStep (7, { false, 67, 100 });
        const auto longer = (juce::int64) stepSamples * 16 * 200;
        check (noteOns (run (a, longer)) == noteOns (run (b, longer)), "only on steps below 100% draw (an off step's chance does not move the others' draws)");
    }

    std::printf ("Probability: statistics over 10,000 cycles\n");
    {
        const std::array<int, StepSequencer::numSteps> chances { 0, 5, 10, 20, 25, 33, 40, 50, 60, 66, 75, 80, 90, 95, 99, 100 };
        StepSequencer seq;
        setPattern (seq, chances);
        constexpr int cycles = 10000;
        std::array<int, StepSequencer::numSteps> played {};
        juce::MidiBuffer midi;
        midi.ensureSize (8192);
        constexpr int block = 48000;   // 8 steps a block
        const juce::int64 total = (juce::int64) cycles * StepSequencer::numSteps * stepSamples;
        for (juce::int64 position = 0; position < total; position += block)
        {
            midi.clear();
            seq.process (midi, block, { true, (double) position / samplesPerBeat, bpm }, {});
            for (const auto m : midi)
                if (m.getMessage().isNoteOn())
                    ++played[(size_t) (m.getMessage().getNoteNumber() - 60)];
        }
        bool within = true;
        double worst = 0.0;
        for (int i = 0; i < StepSequencer::numSteps; ++i)
        {
            const double rate = 100.0 * played[(size_t) i] / cycles;
            worst = std::max (worst, std::abs (rate - chances[(size_t) i]));
            within = within && std::abs (rate - chances[(size_t) i]) <= 1.5;
        }
        std::printf ("        (largest difference %.2f points)\n", worst);
        check (within, "each step's play rate is within 1.5 points of its chance (0, 5, 10 ... 99, 100%)");
        check (played[0] == 0 && played[15] == cycles, "0% never plays, 100% always does");
    }

    std::printf ("Probability: repeatability\n");
    {
        StepSequencer a, b, c;
        setPattern (a, allAt (50));
        setPattern (b, allAt (50));
        setPattern (c, allAt (50));
        const auto total = (juce::int64) stepSamples * 16 * 16;
        const auto first = run (a, total, { 512 });
        check (first == run (b, total, { 1, 31, 4096, 64, 777 }), "the same transport start renders the same steps, whatever the block sizes");
        check (! (noteOns (first) == noteOns (run (c, total, { 512 }, 64.0))), "a different start (four bars later) draws differently");

        // Successive cycles vary.
        std::vector<int> cycleMasks;
        for (const auto& e : noteOns (first))
        {
            const auto cycle = (size_t) (e.sample / ((juce::int64) stepSamples * 16));
            if (cycleMasks.size() <= cycle) cycleMasks.resize (cycle + 1, 0);
            cycleMasks[cycle] |= 1 << (e.note - 60);
        }
        bool varies = false;
        for (size_t i = 1; i < cycleMasks.size(); ++i)
            varies = varies || cycleMasks[i] != cycleMasks[0];
        check (varies, "successive cycles of the pattern play different steps");

        // A loop back to the start (a jump) draws again from that position: the same as the first time.
        StepSequencer looped;
        setPattern (looped, allAt (50));
        const auto stretch = (juce::int64) stepSamples * 16 * 4;
        const auto once = noteOns (run (looped, stretch));
        const auto again = noteOns (run (looped, stretch));   // run() starts at beat 0: a jump back
        check (once == again, "a host loop back to the same position replays the same draws");
    }

    std::printf ("Probability: a tie or slide onto a skipped step ends there\n");
    {
        for (const bool slide : { false, true })
        {
            StepSequencer seq;
            seq.prepare (sampleRate);
            seq.setStep (0, { true, 60, 100, ! slide, slide });
            seq.setStep (1, { true, 62, 100, false, false, 0 });   // never plays
            for (int i = 2; i < StepSequencer::numSteps; ++i)
                seq.setStep (i, { false, 64, 100 });
            const auto events = run (seq, (juce::int64) stepSamples * 2);
            const bool ok = events.size() == 2 && events[0] == Event { 0, 1, 60 } && events[1] == Event { stepSamples, 0, 60 };
            check (ok, slide ? "a slide onto a skipped step: no note-on, no CC 68, the held note ends at the step's start"
                             : "a tie onto a skipped step: the held note ends at the step's start");
        }

        // At 50%: where the step plays, the tie holds over it; where it is skipped, the tie ends at its start.
        StepSequencer seq;
        seq.prepare (sampleRate);
        seq.setStep (0, { true, 60, 100, true, false });
        seq.setStep (1, { true, 62, 100, false, false, 50 });
        for (int i = 2; i < StepSequencer::numSteps; ++i)
            seq.setStep (i, { false, 64, 100 });
        const auto events = run (seq, (juce::int64) stepSamples * 16 * 200);
        bool onlyTheTiedNote = true, endsRight = true;
        int endedAtSkip = 0, heldOver = 0;
        const auto gate = juce::roundToInt (0.5 * stepSamples);
        for (const auto& e : events)
        {
            onlyTheTiedNote = onlyTheTiedNote && e.note == 60 && e.kind != 2;
            if (e.kind == 0)
            {
                const auto inCycle = e.sample % ((juce::int64) stepSamples * 16);
                if (inCycle == stepSamples) ++endedAtSkip;
                else if (inCycle == stepSamples + gate) ++heldOver;
                else endsRight = false;
            }
        }
        check (onlyTheTiedNote && endsRight && endedAtSkip > 70 && heldOver > 70,
               "at 50%: the tie ends at the skipped step's start or holds over the step that plays, and the step itself never sounds");
    }

    std::printf ("Probability: the pattern tools, undo and ENTER carry the chance\n");
    {
        StepSequencer::Pattern p {};
        for (int i = 0; i < StepSequencer::numSteps; ++i)
            p[(size_t) i] = { i % 3 != 0, 48 + i, 64 + i, i == 4, i == 9, 5 * i };
        const auto chanceFollowsNote = [] (const StepSequencer::Pattern& before, const StepSequencer::Pattern& after, int length, int semitones)
        {
            for (int i = 0; i < length; ++i)
            {
                bool found = false;
                for (int j = 0; j < length; ++j)
                    found = found || (after[(size_t) j].note == before[(size_t) i].note + semitones && after[(size_t) j].chance == before[(size_t) i].chance);
                if (! found) return false;
            }
            for (int i = length; i < StepSequencer::numSteps; ++i)
                if (after[(size_t) i].chance != before[(size_t) i].chance) return false;
            return true;
        };
        bool ok = true;
        for (int length : { 16, 7 })
        {
            ok = ok && chanceFollowsNote (p, PatternTools::shiftLeft (p, length), length, 0)
                    && chanceFollowsNote (p, PatternTools::shiftRight (p, length), length, 0)
                    && chanceFollowsNote (p, PatternTools::reverse (p, length), length, 0)
                    && chanceFollowsNote (p, PatternTools::octaveUp (p, length), length, 12)
                    && chanceFollowsNote (p, PatternTools::octaveDown (p, length), length, -12)
                    && PatternTools::shiftLeft (p, length)[0].chance == p[1].chance
                    && PatternTools::reverse (p, length)[0].chance == p[(size_t) length - 1].chance;
        }
        check (ok, "shift left / right, reverse and octave up / down move each step's chance with its note (16 and 7 steps)");

        bool kept = true;
        const auto sameChances = [&p] (const StepSequencer::Pattern& q)
        {
            for (int i = 0; i < StepSequencer::numSteps; ++i)
                if (q[(size_t) i].chance != p[(size_t) i].chance) return false;
            return true;
        };
        kept = sameChances (PatternTools::clear (p, 16)) && sameChances (PatternTools::randomise (p, 16, 0, StepSequencer::Scale::major, 7))
            && sameChances (PatternTools::fillWithScale (p, 2, StepSequencer::Scale::dorian));
        check (kept, "clear, randomise and filling with the scale keep every step's chance");

        PatternHistory history;
        auto pattern = p;
        history.remember (pattern);
        pattern[3].chance = 77;   // only the chance changes
        check (history.undo (pattern) && pattern[3].chance == p[3].chance, "UNDO takes back a change of a step's chance alone");

        NoteEntry entry;
        entry.arm();
        entry.start (2);
        auto entered = p;
        entry.enter (entered, 70, 90, 16, 0, StepSequencer::Scale::off);
        check (entered[2].note == 70 && entered[2].chance == p[2].chance, "ENTER writes the note and keeps the step's chance");
    }

    return failures;
}
