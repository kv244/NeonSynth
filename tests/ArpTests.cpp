// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    The arpeggiator (v1.18.3).

      - The rules alone (sequencer/Arpeggiator.h), in ArpRuleTests.cpp, compiled into this program.
      - The router playing it (plugin/MidiRouter.h), with no processor or voices: the same MIDI at
        blocks of 1, 31, 64, 512 and 4096 samples, a key one sample before and after a step, CHORD,
        rests, ties, slides and chance, the clock (RUN, the arp's own, a host that starts, stops,
        loops and jumps, SYNC off), what the editor shows, and no note left sounding whatever is
        switched while one plays, by hand and with random sessions.

    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target ArpTests
    Run the resulting ArpTests executable; it exits non-zero on failure.
*/
#include "plugin/MidiRouter.h"
#include "plugin/PlayingSynthesiser.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <thread>
#include <vector>

int runArpRuleTests();   // ArpRuleTests.cpp: the rules alone; returns how many checks failed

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
    // The router

    constexpr double rate = 48000.0;
    constexpr juce::int64 stepSamples = 6000;      // 120 BPM, 1/16
    constexpr int sequenced = StepSequencer::midiChannel;
    constexpr int keyboard = MidiRouter::keyboardChannel;

    struct Host : juce::AudioPlayHead
    {
        double beat = 0.0, bpm = 120.0;
        bool playing = false, givesBeat = true;

        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo info;
            info.setIsPlaying (playing);
            if (givesBeat)
                info.setPpqPosition (beat);
            info.setBpm (bpm);
            return info;
        }
    };

    struct Sent
    {
        juce::int64 sample;
        juce::MidiMessage message;
    };

    /** A sequencer, a synth with no voices and the router, driven by a script of keys (at any
        sample) and changes (which, as parameters do, take effect between blocks). */
    struct Rig
    {
        StepSequencer sequencer;
        PlayingSynthesiser synth;
        MidiRouter router { sequencer, synth };
        MidiRouter::Controls controls;
        Host host;
        bool hasHost = false;
        int blockSize = 512;
        juce::int64 now = 0;
        std::multimap<juce::int64, juce::MidiMessage> keys;
        std::multimap<juce::int64, std::function<void()>> changes;
        std::vector<Sent> sent;

        explicit Rig (Order order = Order::up)
        {
            for (int i = 0; i < StepSequencer::numSteps; ++i)
                sequencer.setStep (i, { true, 36 + i, 100 });
            sequencer.prepare (rate);
            router.prepare (4096);
            controls.sampleRate = rate;
            controls.arp = order;
        }

        void setStep (int index, const StepSequencer::Step& s) { sequencer.setStep (index, s); }
        void down (juce::int64 at, int note)                 { keys.emplace (at, juce::MidiMessage::noteOn (1, note, (juce::uint8) 90)); }
        void up (juce::int64 at, int note)                   { keys.emplace (at, juce::MidiMessage::noteOff (1, note)); }
        void at (juce::int64 sample, std::function<void()> f) { changes.emplace (sample, std::move (f)); }

        void runTo (juce::int64 end)
        {
            while (now < end)
            {
                for (auto c = changes.begin(); c != changes.end() && c->first <= now; c = changes.erase (c))
                    c->second();
                auto next = juce::jmin (end, now + blockSize);
                if (! changes.empty())
                    next = juce::jmin (next, changes.begin()->first);
                const int length = (int) (next - now);

                juce::MidiBuffer input;
                for (auto k = keys.begin(); k != keys.end() && k->first < next; k = keys.erase (k))
                    input.addEvent (k->second, (int) (k->first - now));
                for (const auto event : router.buildPlayMidi (input, length, controls, hasHost ? &host : nullptr))
                    sent.push_back ({ now + event.samplePosition, event.getMessage() });
                if (host.playing)
                    host.beat += length * host.bpm / (60.0 * rate);
                now = next;
            }
        }

        Notes notes (int channel = sequenced, juce::int64 from = 0) const
        {
            Notes out;
            for (const auto& s : sent)
                if (s.message.isNoteOn() && s.message.getChannel() == channel && s.sample >= from)
                    out.push_back (s.message.getNoteNumber());
            return out;
        }

        std::vector<juce::int64> samples (bool ons = true, juce::int64 from = 0) const
        {
            std::vector<juce::int64> out;
            for (const auto& s : sent)
                if ((ons ? s.message.isNoteOn() : s.message.isNoteOff()) && s.message.getChannel() == sequenced && s.sample >= from)
                    out.push_back (s.sample);
            return out;
        }

        /** What a synth would still hold, on the arp's channel, the keyboard's and the step keys'. */
        std::set<std::pair<int, int>> sounding() const
        {
            std::set<std::pair<int, int>> held;
            for (const auto& s : sent)
            {
                const std::pair<int, int> note { s.message.getChannel(), s.message.getNoteNumber() };
                if (s.message.isNoteOn())
                    held.insert (note);
                else if (s.message.isNoteOff())
                    held.erase (note);
            }
            return held;
        }

        std::vector<std::string> log() const
        {
            std::vector<std::string> lines;
            lines.reserve (sent.size());
            for (const auto& s : sent)
                lines.push_back (std::to_string (s.sample) + ": " + s.message.getDescription().toStdString());
            return lines;
        }
    };

    using Samples = std::vector<juce::int64>;
    juce::int64 firstOf (const Samples& s)   { return s.empty() ? -1 : s.front(); }
    juce::int64 lastOf (const Samples& s)    { return s.empty() ? -1 : s.back(); }

    void playingTests()
    {
        std::printf ("Playing the steps\n");
        {
            Rig r;
            for (const int n : { 60, 64, 67 })
                r.down (100, n);
            r.runTo (100 + 7 * stepSamples);
            checkNotes (r.notes(), { 60, 64, 67, 60, 64, 67, 60 }, "RUN off: the held keys play in turn");
            check (r.samples() == Samples ({ 100, 6100, 12100, 18100, 24100, 30100, 36100 }), "from beat 0 at the first key's sample");
            check (firstOf (r.samples (false)) == 3100, "with the step's gate");
            check (r.notes (keyboard).empty(), "and the keys themselves are not played");
            bool velocities = true;
            for (const auto& s : r.sent)
                velocities = velocities && (! s.message.isNoteOn() || s.message.getVelocity() == 100);
            check (velocities, "at the step's velocity");

            r.up (r.now + 1000, 60);
            r.up (r.now + 1000, 64);
            r.up (r.now + 1000, 67);
            const auto last = r.now;
            r.runTo (last + 4 * stepSamples);
            check (r.samples (true, last).size() == 1 && r.sounding().empty() && r.router.getArpShown().count == 0
                       && r.sequencer.getCurrentStep() == -1,
                   "the keys up: the clock stops, the last note runs out its gate");
            check (lastOf (r.samples (false)) == last + stepSamples / 2, "to its last sample");
            r.down (r.now + 50, 72);
            const auto again = r.now + 50;
            r.runTo (again + 100);
            check (r.samples (true, again) == Samples ({ again }), "a new key starts at beat 0 again, at its sample");
        }
        {
            Rig r;
            r.setStep (1, { false, 60, 100 });
            r.setStep (3, { true, 60, 100, false, false, 0 });
            for (const int n : { 60, 64, 67 })
                r.down (0, n);
            r.runTo (6 * stepSamples);
            checkNotes (r.notes(), { 60, 64, 67, 60 }, "a rest and a step chance skips do not advance the arp");
        }
        {
            Rig r;
            r.setStep (0, { true, 60, 100, true, false });
            r.setStep (2, { true, 60, 80, false, true });
            for (const int n : { 60, 64, 67 })
                r.down (0, n);
            r.runTo (4 * stepSamples);
            checkNotes (r.notes(), { 60, 64, 67 }, "a step tied into holds the note and does not advance; a slide goes to the next");
            check (firstOf (r.samples (false)) == stepSamples + stepSamples / 2, "the tied note ends a gate into the step it holds over");
            std::vector<std::string> slide;
            for (const auto& s : r.sent)
                if (s.sample == 3 * stepSamples)
                    slide.push_back (s.message.isController() ? "cc" + std::to_string (s.message.getControllerNumber()) + "=" + std::to_string (s.message.getControllerValue())
                                                              : (s.message.isNoteOn() ? "on" : "off") + std::to_string (s.message.getNoteNumber()));
            check (slide == std::vector<std::string> ({ "cc68=127", "on67", "off64", "cc68=0" }), "the slide is the CC 68 contract on channel 16");
        }
        for (const auto mode : { MidiRouter::SequencerMode::layer, MidiRouter::SequencerMode::replace, MidiRouter::SequencerMode::transpose })
        {
            Rig r;
            r.controls.sequencerOn = true;
            r.controls.sequencerMode = mode;
            r.runTo (2 * stepSamples);
            const bool silent = r.sent.empty();
            r.down (2 * stepSamples + 10, 64);
            r.runTo (4 * stepSamples + 1);
            check (silent && r.notes() == Notes ({ 64, 64 }) && r.samples() == Samples ({ 3 * stepSamples, 4 * stepSamples }) && r.notes (keyboard).empty(),
                   "RUN on, mode " + juce::String ((int) mode) + ": silent with no key, then the key on RUN's grid, not transposed, not played itself");
        }
    }

    void sampleOrderTests()
    {
        std::printf ("Keys and steps in sample order\n");
        for (const int blockSize : { 1, 31, 64, 512, 4096, 48000 })
        {
            const auto after = [blockSize] (int offset)   // C from the start; E pressed `offset` samples from the second step
            {
                Rig r;
                r.blockSize = blockSize;
                r.down (0, 60);
                r.down (stepSamples + offset, 64);
                r.runTo (3 * stepSamples);
                return r.notes();
            };
            check (after (-1) == Notes ({ 60, 64, 60 }) && after (0) == Notes ({ 60, 64, 60 }) && after (1) == Notes ({ 60, 60, 64 }),
                   "blocks of " + juce::String (blockSize) + ": a key one sample before a step, or on it, is in its pool; one sample after is not");
        }

        const auto session = [] (int blockSize)
        {
            std::vector<std::string> all;
            for (int o = (int) Order::up; o <= (int) Order::random; ++o)
            {
                Rig r ((Order) o);
                r.blockSize = blockSize;
                r.controls.arpOctaves = 1 + o % 4;
                r.controls.swing = 0.3f;
                r.setStep (2, { true, 60, 90, true, false });
                r.setStep (5, { true, 60, 70, false, true });
                r.setStep (6, { true, 60, 70, false, true });
                r.setStep (7, { false, 60, 70 });
                r.setStep (9, { true, 60, 110, false, false, 50 });
                r.setStep (10, { true, 60, 110, true, false, 50 });
                juce::int64 t = 77;
                for (const int n : { 60, 67, 64, 71 })
                    r.down (t += 1501, n);
                r.up (t += 20001, 67);
                r.at (32768, [&r] { r.controls.hold = true; });
                r.up (40000, 60);
                r.down (47999, 62);
                r.up (48001, 62);
                r.at (65536, [&r] { r.controls.hold = false; });
                r.at (81920, [&r] { r.controls.chord = Chord::Type::minor7; });
                r.down (90001, 57);
                for (const int n : { 57, 64, 71 })
                    r.up (100003, n);
                r.down (100003, 50);   // the pool empties and fills on one sample
                r.up (120000, 50);
                r.runTo (131072);
                const auto log = r.log();
                all.insert (all.end(), log.begin(), log.end());
            }
            return all;
        };
        const auto reference = session (1);
        bool same = reference.size() > 200;
        for (const int blockSize : { 31, 64, 512, 4096 })
            same = same && session (blockSize) == reference;
        check (same, "keys mid-block, HOLD, CHORD, ties, slides, swing and chance in every order: the same MIDI at blocks of 1, 31, 64, 512 and 4096 ("
                         + juce::String ((int) reference.size()) + " events)");
    }

    void holdAndChordTests()
    {
        std::printf ("HOLD\n");
        {
            Rig r;
            r.controls.hold = true;
            r.down (0, 60);
            r.up (100, 60);
            r.down (stepSamples + 1, 64);
            r.up (stepSamples + 100, 64);
            r.runTo (4 * stepSamples);
            checkNotes (r.notes(), { 60, 60, 64, 60 }, "released keys go on, and a second one adds to them");
            r.down (4 * stepSamples + 1, 67);
            r.runTo (5 * stepSamples);
            r.controls.hold = false;
            r.runTo (7 * stepSamples);
            checkNotes (r.notes (sequenced, 4 * stepSamples), { 64, 67, 67 }, "HOLD off: only the key still down stays");
            r.up (r.now, 67);
            r.runTo (r.now + 2 * stepSamples);
            check (r.sounding().empty(), "and then it ends");
        }
        {
            Rig r;
            r.controls.hold = true;
            for (int n = 40; n <= 56; ++n)
            {
                r.down (0, n);
                r.up (1, n);
            }
            r.runTo (18 * stepSamples);
            const auto played = r.notes (sequenced, 1);
            check (r.router.getArpShown().count == 16 && std::find (played.begin(), played.end(), 40) == played.end()
                       && std::find (played.begin(), played.end(), 56) != played.end(),
                   "17 keys latched: the first is gone, the other 16 play");
        }

        std::printf ("CHORD\n");
        {
            Rig r;
            r.controls.chord = Chord::Type::major7;
            r.controls.voiceLimit = 1;
            r.controls.chordSteps = true;
            r.down (0, 60);
            r.runTo (5 * stepSamples);
            checkNotes (r.notes(), { 60, 64, 67, 71, 60 }, "the key's chord, every note of it with VOICES at 1, one at a time with CHORD STEPS on");
            const auto shown = r.router.getChordShown();
            check (shown.type == Chord::Type::major7 && shown.notes.count == 4 && shown.played == 4 && ! shown.silent, "its name is published");
            r.down (5 * stepSamples, 50);
            r.runTo (7 * stepSamples);
            checkNotes (r.notes (sequenced, 5 * stepSamples), { 61, 50 }, "a newer key's chord takes over, on from the last note in Up");
            r.up (r.now, 50);
            r.runTo (r.now + 1);
            check (r.router.getChordShown().notes.note[0] == 60, "the newer key up: the older key's chord again");
            r.router.pushStepKey (62, 100);
            r.runTo (r.now + 100);
            r.router.pushStepKey (62, 0);
            r.runTo (r.now + 100);
            checkNotes (r.notes (MidiRouter::stepKeyChannel), { 62 }, "a step key plays its note alone, on its own channel");
        }
        {
            Rig r;
            r.controls.chord = Chord::Type::diatonic;
            r.controls.key = 0;
            r.controls.scale = StepSequencer::Scale::major;
            r.down (0, 62);
            r.runTo (3 * stepSamples);
            checkNotes (r.notes(), { 62, 65, 69 }, "Diatonic follows KEY and SCALE (D in C major)");
            r.controls.chord = Chord::Type::major;   // D F# A: not in C major
            const auto from = r.now;
            r.runTo (r.now + 3 * stepSamples);
            check (r.notes (sequenced, from).empty() && r.sounding().empty(), "a chord SCALE silences: nothing plays");
            check (r.router.getChordShown().silent && r.router.getArpShown().count == 0, "and the header is told why");
            r.controls.key = 2;
            const auto fits = r.now;
            r.runTo (r.now + stepSamples);
            checkNotes (r.notes (sequenced, fits), { 62 }, "KEY changed so that it fits: it plays from its first note");
        }
    }

    void clockTests()
    {
        std::printf ("The clock\n");
        {
            Rig r;   // a stopped host: the arp's own clock at the host's tempo, then the host's grid
            r.hasHost = true;
            r.host.bpm = 60.0;
            for (const int n : { 60, 64, 67, 71 })
                r.down (1000, n);
            r.runTo (1000 + 12000 + 1000);
            check (r.samples() == Samples ({ 1000, 13000 }) && juce::exactlyEqual (r.router.getSequencerTempo(), 60.0f),
                   "SYNC on, host stopped: from beat 0 at the key, at the host's tempo");
            r.host.beat = 8.125;   // half way through a step: the next is 6000 samples on
            r.host.playing = true;
            const auto start = r.now;
            r.runTo (start + 13000);
            check (r.samples (true, start) == Samples ({ start + 6000 }) && r.notes (sequenced, start) == Notes ({ 60 }) && r.router.isSequencerFollowingHost(), "the host starts: the next step is on its grid, with the first note");
            check (firstOf (r.samples (false, start)) == 13000 + 6000, "and the note sounding ends at its own gate, not cut");
            r.host.beat = 4.0;   // a loop
            const auto loop = r.now;
            r.runTo (loop + 13000);
            check (r.samples (true, loop) == Samples ({ loop, loop + 12000 }) && r.notes (sequenced, loop) == Notes ({ 60, 64 }), "the host loops: the order starts again");
            r.host.playing = false;
            const auto stop = r.now;
            r.runTo (stop + 12000);
            check (r.samples (true, stop) == Samples ({ stop }) && firstOf (r.samples (false, stop)) == stop && r.notes (sequenced, stop) == Notes ({ 60 }),
                   "the host stops, keys held: what sounds ends and the arp goes on from beat 0");
        }
        {
            Rig r;   // a tie over the host's start
            r.setStep (0, { true, 60, 100, true, false });
            r.hasHost = true;
            r.down (0, 60);
            r.runTo (1000);
            r.host.beat = 0.125;
            r.host.playing = true;
            r.runTo (10000);
            check (r.samples() == Samples ({ 0 }) && r.samples (false) == Samples ({ 1000 + stepSamples / 2 + stepSamples / 2 }), "a tied note goes on into the step on the host's grid");
        }
        {
            Rig r;   // a playing host, RUN off
            r.hasHost = true;
            r.host.playing = true;
            r.down (stepSamples + 5, 60);
            r.runTo (3 * stepSamples);
            check (r.samples() == Samples ({ 2 * stepSamples }), "SYNC on, host playing: a key waits for the host's next step");

            Rig free;
            free.hasHost = true;
            free.host.playing = true;
            free.host.bpm = 90.0;
            free.controls.sync = false;
            free.down (stepSamples + 5, 60);
            free.runTo (3 * stepSamples);
            check (free.samples() == Samples ({ stepSamples + 5, 2 * stepSamples + 5 }) && ! free.router.isSequencerFollowingHost(), "SYNC off: the arp's own clock at TEMPO, at once");

            Rig noBeat;
            noBeat.hasHost = true;
            noBeat.host.playing = true;
            noBeat.host.givesBeat = false;
            noBeat.host.bpm = 60.0;
            noBeat.down (7, 60);
            noBeat.runTo (13000);
            check (noBeat.samples() == Samples ({ 7, 12007 }), "a host with a tempo but no position: its own clock at that tempo");
        }
        {
            Rig r;   // RUN on with a stopped host: the keys still play, on the arp's own clock
            r.hasHost = true;
            r.controls.sequencerOn = true;
            r.runTo (1000);
            check (r.sent.empty(), "RUN on, host stopped, no key: silent");
            r.down (1000, 60);
            r.runTo (1000 + 2 * stepSamples);
            check (r.samples() == Samples ({ 1000, 1000 + stepSamples }), "RUN on, host stopped: from beat 0 at the key, as with RUN off");
            r.host.beat = 8.125;   // half way through a step
            r.host.playing = true;
            const auto start = r.now;
            r.runTo (start + stepSamples);
            check (r.samples (true, start) == Samples ({ start + stepSamples / 2 }) && r.router.isSequencerFollowingHost(),
                   "the host starts with RUN on: the next step is on its grid");
            r.host.playing = false;
            const auto stop = r.now;
            r.runTo (stop + stepSamples);
            check (r.samples (true, stop) == Samples ({ stop }), "the host stops, RUN on: the arp goes on from beat 0");
        }
        {
            Rig r;   // one key up and another down on the same sample, under a tie
            r.setStep (0, { true, 60, 100, true, false });
            r.down (0, 60);
            r.up (1000, 60);
            r.down (1000, 67);
            r.runTo (stepSamples);
            check (r.samples() == Samples ({ 0, 1000 }) && r.notes() == Notes ({ 60, 67 }) && r.samples (false) == Samples ({ 1000 }),
                   "a key up and the next down on one sample: the clock and the order start again there");
            Rig gate;
            gate.down (0, 60);
            gate.up (1000, 60);
            gate.down (1000, 67);
            gate.runTo (stepSamples);
            check (gate.samples() == Samples ({ 0, 1000 }) && gate.samples (false) == Samples ({ 3000, 4000 }), "and a note without a tie runs out its gate over it");
        }
        {
            Rig r;   // RUN switched off under a held key: the clock goes on
            r.controls.sequencerOn = true;
            r.down (100, 60);
            r.at (2 * stepSamples + 100, [&r] { r.controls.sequencerOn = false; });
            r.runTo (4 * stepSamples);
            check (r.samples() == Samples ({ stepSamples, 2 * stepSamples, 3 * stepSamples }), "RUN off with a key held: the same clock goes on");
        }

        // Random repeats: a render from the same start, whichever clock.
        const auto render = [] (bool sync, double beat, int blockSize)
        {
            Rig r (Order::random);
            r.hasHost = true;
            r.host.playing = true;
            r.host.beat = beat;
            r.controls.sync = sync;
            r.blockSize = blockSize;
            for (const int n : { 60, 62, 64, 65, 67, 69 })
                r.down (3000, n);
            r.runTo (30 * stepSamples);
            return r.notes();
        };
        check (render (true, 4.0, 512) == render (true, 4.0, 77) && render (false, 4.0, 512) == render (false, 4.0, 77),
               "Random: a render from the same start repeats, SYNC on and off");
        check (render (true, 4.0, 512) != render (true, 8.0, 512) && render (false, 4.0, 512) != render (false, 8.0, 512), "and from another start differs");
        {
            Rig r (Order::random);
            Notes first, second;
            for (const int n : { 60, 62, 64, 65, 67, 69 })
            {
                r.down (0, n);
                r.up (16 * stepSamples, n);
                r.down (20 * stepSamples, n);
            }
            r.runTo (16 * stepSamples);
            first = r.notes();
            r.runTo (36 * stepSamples);
            second = r.notes (sequenced, 20 * stepSamples);
            check (first.size() == 16 && second.size() == 16 && first != second, "with no host, each time the keys go down Random plays something new");
        }
    }

    /** The steps' chance and the block size (issues 192 and 193). */
    void chanceAndBlockSizeTests()
    {
        std::printf ("Chance, and the block size\n");
        const auto halfChance = [] (Rig& r)
        {
            for (int i = 0; i < StepSequencer::numSteps; ++i)
                r.setStep (i, { true, 40 + i, 100, false, false, 50 });
        };

        // Which steps play on each press of one key, a whole pattern each; host: none, stopped, playing with SYNC off.
        const auto presses = [&] (int host, int blockSize)
        {
            Rig r;
            halfChance (r);
            r.blockSize = blockSize;
            r.hasHost = host > 0;
            r.host.playing = host == 2;
            r.controls.sync = host != 2;
            std::vector<Samples> played;
            for (int press = 0; press < 6; ++press)
            {
                const auto start = r.now + 77;
                r.down (start, 60);
                r.up (start + 16 * stepSamples - 10, 60);
                r.runTo (start + 17 * stepSamples);
                auto samples = r.samples (true, start);
                for (auto& s : samples)
                    s -= start;
                played.push_back (samples);
            }
            return played;
        };
        for (const int host : { 0, 1, 2 })
        {
            const auto played = presses (host, 512);
            const std::set<Samples> different (played.begin(), played.end());
            check (different.size() == played.size() && presses (host, 77) == played,
                   juce::String (host == 0 ? "no host" : host == 1 ? "host stopped" : "host playing, SYNC off")
                       + ": each press of a key draws its own steps, the same at every block size");
        }

        {
            Rig r (Order::random);   // the processor's reset: a render from it repeats
            halfChance (r);
            const auto press = [&r]
            {
                const auto start = r.now;
                for (const int n : { 60, 62, 64, 65, 67 })
                {
                    r.down (start, n);
                    r.up (start + 16 * stepSamples - 10, n);
                }
                r.runTo (start + 17 * stepSamples);
                auto samples = r.samples (true, start);
                for (auto& s : samples)
                    s -= start;
                return std::pair { r.notes (sequenced, start), samples };
            };
            r.router.restartDraws();
            const auto first = press(), second = press();
            r.router.restartDraws();
            check (first != second && press() == first, "after a reset the same steps and Random notes play again");
        }

        // A playing host: the first key anywhere, also within the 2 ms of drift after a step.
        for (const bool run : { false, true })
        {
            bool same = true, onGrid = true;
            for (const auto order : { Order::up, Order::random })
                for (const juce::int64 late : { 0, 1, 20, 60, 90, 120, 3000 })
                {
                    const auto render = [&] (int blockSize)
                    {
                        Rig r (order);
                        halfChance (r);
                        r.setStep (7, { true, 47, 100 });
                        r.setStep (8, { true, 48, 100 });
                        r.blockSize = blockSize;
                        r.hasHost = r.host.playing = true;
                        r.controls.sequencerOn = run;
                        for (const int n : { 60, 62, 64, 65, 67 })
                            r.down (7 * stepSamples + late, n);
                        r.runTo (30 * stepSamples);
                        return std::pair { firstOf (r.samples()), r.log() };
                    };
                    const auto reference = render (1);
                    onGrid = onGrid && reference.first == (late == 0 ? 7 : 8) * stepSamples;
                    for (const int blockSize : { 31, 64, 480, 512, 4096 })
                        same = same && render (blockSize) == reference;
                }
            check (same && onGrid, "RUN " + juce::String (run ? "on" : "off")
                                       + ", host playing: a key joins at the next step, with the same notes at every block size");
        }
    }

    void enterAndShownTests()
    {
        std::printf ("ENTER and what the editor shows\n");
        {
            Rig r;
            r.down (0, 60);
            r.runTo (stepSamples + 10);
            r.router.setNoteEntryArmed (true);
            r.down (r.now + 5, 72);
            const auto from = r.now;
            r.runTo (from + 3 * stepSamples);
            int note = 0, velocity = 0;
            check (r.notes (sequenced, from).empty() && r.notes (keyboard, from) == Notes ({ 72 }) && r.router.popEnteredNote (note, velocity) && note == 72
                       && r.router.getArpShown().count == 0 && r.sequencer.getCurrentStep() == -1,
                   "ENTER: the arp pauses, a key plays itself and writes a step");
            r.router.setNoteEntryArmed (false);
            const auto resumed = r.now;
            r.runTo (resumed + 2 * stepSamples);
            checkNotes (r.notes (sequenced, resumed), { 60, 72 }, "ENTER off: the arp goes on with the keys held");
            check (r.sounding().count ({ keyboard, 72 }) == 0, "and they no longer sound themselves");
        }
        {
            Rig r (Order::down);
            r.controls.arpOctaves = 2;
            r.setStep (0, { true, 60, 100, true, false });
            r.setStep (2, { false, 60, 100 });
            for (const int n : { 60, 67, 64 })
                r.down (0, n);
            r.runTo (3 * stepSamples + 1);
            const auto shown = r.router.getArpShown();
            check (shown.count == 3 && shown.pool[0] == 67 && shown.pool[1] == 64 && shown.pool[2] == 60, "Down: the pool high to low, one octave");
            check (shown.playingSlot == 1 && shown.playingNote == 76, "the note sounding: its slot, and its own octave");
            const auto stepNote = [&r] (int i) { return r.router.getArpStepNote (i); };
            check (stepNote (0) == 79 && stepNote (1) == 79 && stepNote (2) == -1 && stepNote (3) == 76 && stepNote (4) == -1 && stepNote (-1) == -1 && stepNote (16) == -1,
                   "each step's note: a step tied into shows the note it holds, a rest and the steps to come none");
            r.runTo (16 * stepSamples + 1);
            check (stepNote (0) >= 0 && stepNote (3) == -1, "a new pass clears them");
            r.controls.arp = Order::asPlayed;
            r.runTo (r.now + 1);
            const auto played = r.router.getArpShown();
            check (played.pool[0] == 60 && played.pool[1] == 67 && played.pool[2] == 64, "As played: in the order pressed");
            r.controls.arp = Order::off;
            r.runTo (r.now + 1);
            check (r.router.getArpShown().count == 0 && r.router.getArpShown().playingSlot == -1 && stepNote (0) == -1, "ARP Off: nothing to show");
        }
        {
            // The pool and its state always match: each pool is n notes of one pitch class run, so a mix shows.
            ArpSource source;
            source.setOrder (Order::up, 1);
            std::atomic<bool> stop { false };
            std::thread writer ([&]
            {
                std::vector<Arpeggiator::Pool> pools;
                for (int n = 1; n <= 16; ++n)
                {
                    Arpeggiator::Pool p;
                    for (int i = 0; i < n; ++i)
                        p.add (n * 6 + i, (std::uint64_t) i);
                    pools.push_back (p);
                }
                for (size_t i = 0; ! stop.load(); ++i)
                {
                    source.setPool (pools[i % pools.size()]);
                    source.publish (true);
                    for (int spin = 0; spin < 40; ++spin)   // leave the reader some room
                        std::atomic_signal_fence (std::memory_order_seq_cst);
                }
            });
            bool whole = true;
            int reads = 0;
            for (int attempt = 0; attempt < 2000000; ++attempt)
            {
                ArpSource::Shown shown;
                if (! source.tryGetShown (shown))
                    continue;   // the writer was at it: getShown() reads again
                ++reads;
                for (int i = 0; i < shown.count; ++i)
                    whole = whole && shown.pool[(size_t) i] == shown.count * 6 + i;
            }
            stop = true;
            writer.join();
            check (whole && reads > 1000, "read from another thread, the pool is always one whole pool");
        }
    }

    //==========================================================================
    void stuckNoteTests()
    {
        std::printf ("No stuck notes\n");
        struct Switch
        {
            const char* name;
            std::function<void (Rig&, bool)> set;
        };
        const std::vector<Switch> switches
        {
            { "ARP",         [] (Rig& r, bool on) { r.controls.arp = on ? Order::off : Order::up; } },
            { "RUN",         [] (Rig& r, bool on) { r.controls.sequencerOn = on; } },
            { "HOLD",        [] (Rig& r, bool on) { r.controls.hold = on; } },
            { "CHORD",       [] (Rig& r, bool on) { r.controls.chord = on ? Chord::Type::minor7 : Chord::Type::off; } },
            { "CHORD STEPS", [] (Rig& r, bool on) { r.controls.chord = Chord::Type::major; r.controls.chordSteps = on; } },
            { "MODE",        [] (Rig& r, bool on) { r.controls.sequencerMode = on ? MidiRouter::SequencerMode::transpose : MidiRouter::SequencerMode::layer; } },
            { "SYNC",        [] (Rig& r, bool on) { r.controls.sync = ! on; } },
            { "ENTER",       [] (Rig& r, bool on) { r.router.setNoteEntryArmed (on); } },
        };

        for (const auto& s : switches)
        {
            bool clean = true;
            for (const bool run : { false, true })
                for (const int host : { 0, 1, 2 })                        // none, stopped, playing
                    for (const int kind : { 0, 1, 2 })                    // a gate, a tie, a slide sounding
                        for (const juce::int64 moment : { (juce::int64) 500, stepSamples - 1, stepSamples + 700 })
                            for (const bool back : { false, true })
                            {
                                Rig r;
                                r.controls.sequencerOn = run;
                                r.hasHost = host > 0;
                                r.host.playing = host == 2;
                                for (int i = 0; i < 16; ++i)
                                    r.setStep (i, { true, 40 + i, 100, kind == 1, kind == 2 });
                                s.set (r, false);
                                r.down (0, 60);
                                r.down (10, 64);
                                r.at (moment, [&] { s.set (r, true); });
                                if (back)
                                    r.at (moment + 4000, [&] { s.set (r, false); });
                                r.runTo (2 * stepSamples + 100);

                                // Every key up, HOLD off; the arp's notes end with the keys, RUN on or off.
                                r.up (r.now, 60);
                                r.up (r.now + 3, 64);
                                r.runTo (r.now + 100);
                                r.controls.hold = false;
                                const bool stepsPlay = r.controls.sequencerOn && (r.controls.arp == Order::off || (! back && juce::String (s.name) == "ENTER"));
                                if (stepsPlay)
                                    r.controls.sequencerOn = false;   // the pattern's own notes, with ARP out of the way
                                r.runTo (r.now + 3 * stepSamples);
                                clean = clean && r.sounding().empty();
                            }
            check (clean, juce::String (s.name) + " switched on, or on and off again, while a note, a tie or a slide sounds: nothing is left");
        }

        {
            Rig r (Order::off);   // a key held (and one HOLD keeps) as ARP goes on
            r.down (0, 60);
            r.runTo (500);
            r.controls.arp = Order::up;
            r.runTo (500 + stepSamples);
            check (r.sounding().count ({ keyboard, 60 }) == 0 && r.notes() == Notes ({ 60 }), "a key held as ARP goes on: its own note ends and it joins the pool");
            r.controls.arp = Order::off;
            r.runTo (r.now + 100);
            check (r.sounding().empty(), "still held as ARP goes off: silent");
            r.up (r.now, 60);
            r.down (r.now + 10, 60);
            r.runTo (r.now + 100);
            check (r.sounding().count ({ keyboard, 60 }) == 1, "until it is pressed again");
        }
        {
            Rig r (Order::off);   // a chord, and HOLD's latched keys, sounding as ARP goes on
            r.controls.chord = Chord::Type::major;
            r.controls.hold = true;
            r.down (0, 60);
            r.up (100, 60);
            r.runTo (500);
            r.controls.arp = Order::up;
            r.runTo (500 + 3 * stepSamples);
            bool noDrone = true;
            for (const auto& held : r.sounding())
                noDrone = noDrone && held.first == sequenced;
            check (noDrone && r.notes() == Notes ({ 60, 64, 67 }), "a chord HOLD keeps as ARP goes on: its notes end and it is the pool");
        }
        {
            Rig r;   // a tied arp note as ARP goes off under RUN: the steps' own notes take over
            r.controls.sequencerOn = true;
            r.setStep (0, { true, 40, 100, true, false });
            r.down (0, 60);
            r.runTo (1000);
            r.controls.arp = Order::off;
            r.runTo (stepSamples + 1);
            check (firstOf (r.samples (false)) == 1000 && r.notes() == Notes ({ 60, 37 }), "ARP off under RUN: the arp's note ends there, the next step plays its own");
        }
        {
            // A chord key latched before ARP, pressed again as a plain key after it: HOLD off must end it.
            Rig r (Order::off);
            r.controls.hold = true;
            r.controls.chord = Chord::Type::major;
            for (const int n : { 60, 62 })
            {
                r.down (r.now, n);
                r.up (r.now + 10, n);
                r.runTo (r.now + 100);
            }
            r.controls.arp = Order::up;
            r.runTo (r.now + 100);
            r.controls.chord = Chord::Type::off;
            r.controls.arp = Order::off;
            r.down (r.now, 60);
            r.up (r.now + 10, 60);
            r.runTo (r.now + 100);
            const bool latched = r.sounding().count ({ keyboard, 60 }) == 1;
            r.controls.hold = false;
            r.runTo (r.now + 100);
            check (latched && r.sounding().empty(), "a chord key HOLD kept, pressed again without CHORD after ARP: HOLD off ends it");
        }
        for (const bool hold : { false, true })
        {
            // Issue 194: a key from ARP's time comes up under a chord that has its pitch.
            Rig r;
            r.controls.chord = Chord::Type::minor;
            r.controls.hold = hold;
            r.down (0, 60);
            if (hold)
                r.up (100, 60);
            r.runTo (stepSamples);
            r.controls.arp = Order::off;
            r.down (r.now + 10, 57);
            r.runTo (r.now + 100);
            r.controls.hold = false;
            if (! hold)
                r.up (r.now, 60);
            r.runTo (r.now + 100);
            const bool whole = r.sounding() == std::set<std::pair<int, int>> { { keyboard, 57 }, { keyboard, 60 }, { keyboard, 64 } };
            r.up (r.now, 57);
            r.runTo (r.now + 100);
            check (whole && r.sounding().empty(), juce::String (hold ? "a key HOLD kept" : "a key held") + " since ARP was on ends without a note of the chord played after it");
        }
        {
            Rig r (Order::off);   // but a key with its own note, pressed after the chord, ends that note
            r.controls.chord = Chord::Type::minor;
            r.down (0, 57);
            r.runTo (100);
            r.controls.chord = Chord::Type::off;
            r.down (100, 60);
            r.up (200, 60);
            r.runTo (300);
            check (r.sounding() == std::set<std::pair<int, int>> { { keyboard, 57 }, { keyboard, 64 } }, "a plain key on a chord's pitch still ends its own note");
        }
        {
            Rig r;   // a host's panic with keys down
            r.down (0, 60);
            r.keys.emplace (stepSamples + 10, juce::MidiMessage::allNotesOff (1));
            r.runTo (4 * stepSamples);
            check (r.samples().size() == 2 && r.sounding().empty(), "all notes off lets go of the keys");
        }
        {
            // STEPS leaves a silent step key marked (SCALE); ARP on and off under it must not keep its next note on.
            Rig r (Order::off);
            r.controls.chord = Chord::Type::major;
            r.controls.chordSteps = true;
            r.controls.scale = StepSequencer::Scale::major;
            r.router.pushStepKey (62, 100);   // D F# A: silent in C major
            r.runTo (100);
            r.controls.arp = Order::up;
            r.runTo (200);
            r.router.pushStepKey (62, 0);
            r.runTo (300);
            r.controls.arp = Order::off;
            r.controls.key = 2;
            r.router.pushStepKey (62, 100);
            r.runTo (400);
            const bool played = ! r.sounding().empty();
            r.router.pushStepKey (62, 0);
            r.runTo (500);
            check (played && r.sounding().empty(), "a step key SCALE keeps silent, held while ARP goes on");
        }
    }

    /** Random sessions: every switch, keys anywhere, a host that starts, stops and jumps. CHORD
        moves only while the arp plays: changed under a latched key with ARP Off it can leave a note
        on, as it has since v1.16.2, and that path is not the arp's. */
    void randomSessionTests()
    {
        std::printf ("Random sessions\n");
        const auto session = [] (int seed, int blockSize, bool everySwitch, bool& stuck)
        {
            juce::Random random (seed);
            Rig r ((Order) (1 + random.nextInt (6)));
            r.blockSize = blockSize;
            r.hasHost = random.nextBool();
            r.host.beat = random.nextInt (64) * 0.25;
            for (int i = 0; i < 16; ++i)
                r.setStep (i, { random.nextInt (4) != 0, 40 + i, 100, random.nextInt (4) == 0, random.nextInt (4) == 0, random.nextInt (4) == 0 ? 50 : 100 });

            bool armed = false;
            constexpr juce::int64 length = 60000;
            for (int note = 48; note < 62; ++note)   // each key two or three times, up before it goes down again
            {
                for (int t = random.nextInt (length / 2); t < length; t += 1 + random.nextInt (length / 4))
                {
                    r.down (t, note);
                    r.up (t += 1 + random.nextInt (length / 4), note);
                }
            }
            for (int i = 0; i < 25; ++i)
            {
                const int what = random.nextInt (everySwitch ? 16 : 13), value = random.nextInt (1000);
                r.at (random.nextInt (length), [&r, &armed, what, value]
                {
                    const auto arping = [&] { return r.controls.arp != Order::off && ! armed; };
                    auto& c = r.controls;
                    switch (what)
                    {
                        case 0:  c.sequencerOn = ! c.sequencerOn; break;
                        case 1:  c.hold = ! c.hold; break;
                        case 2:  c.sync = ! c.sync; break;
                        case 3:  if (arping()) c.chord = (Chord::Type) (value % Chord::numTypes); break;
                        case 4:  c.scale = (StepSequencer::Scale) (value % StepSequencer::numScales); break;
                        case 5:  c.arp = c.arp == Order::off ? Order::off : (Order) (1 + value % 6); break;
                        case 6:  c.arpOctaves = 1 + value % 4; break;
                        case 7:  c.tempo = 60.0f + (float) (value % 180); break;
                        case 8:  c.gate = 0.1f + 0.09f * (float) (value % 11); break;
                        case 9:  c.rate = (StepSequencer::Rate) (value % 5); break;
                        case 10: r.host.playing = ! r.host.playing; break;
                        case 11: r.host.beat = (value % 32) * 0.25; break;
                        case 12: c.sequencerMode = (MidiRouter::SequencerMode) (value % 3); break;
                        case 13: c.arp = c.arp == Order::off ? Order::up : Order::off; break;
                        case 14: armed = value % 2 == 0; r.router.setNoteEntryArmed (armed); break;
                        case 15: c.chordSteps = ! c.chordSteps; break;
                        default: break;
                    }
                });
            }
            r.runTo (2 * length);   // the last key is up well before the end
            r.controls.hold = false;
            if (r.controls.arp == Order::off || everySwitch)
                r.controls.sequencerOn = false;
            r.runTo (r.now + 40000);
            stuck = ! r.sounding().empty();
            return r.log();
        };

        int stuckSessions = 0, different = 0;
        size_t events = 0;
        for (int seed = 0; seed < 60; ++seed)
        {
            bool stuck = false;
            const auto reference = session (seed, 1, false, stuck);
            events += reference.size();
            for (const int blockSize : { 31, 64, 512, 4096 })
                different += session (seed, blockSize, false, stuck) == reference ? 0 : 1;
        }
        check (different == 0 && events > 1000, "60 sessions with ARP on are the same MIDI at every block size (" + juce::String (different) + " differ, "
                                                    + juce::String ((int) events) + " events)");
        for (int seed = 1000; seed < 2500; ++seed)
        {
            bool stuck = false;
            session (seed, 700, seed % 2 == 0, stuck);
            stuckSessions += stuck ? 1 : 0;
        }
        check (stuckSessions == 0, "1500 sessions with every switch moving leave nothing sounding (" + juce::String (stuckSessions) + " did)");
    }

    void reservationTests()
    {
        std::printf ("The playing MIDI's reservation\n");
        Rig r;
        r.controls.gate = 0.05f;
        juce::MidiBuffer input;
        for (int i = 0; i < 4096; ++i)   // one key event on every sample: each press starts the arp's clock
            input.addEvent (i % 2 == 0 ? juce::MidiMessage::noteOn (1, 40 + (i / 2) % 60, (juce::uint8) 100)
                                       : juce::MidiMessage::noteOff (1, 40 + (i / 2) % 60), i);
        for (int b = 0; b < 4; ++b)
            r.router.buildPlayMidi (input, 4096, r.controls, nullptr);
        check (r.router.getPlayMidiHighWater() > 40000 && r.router.getPlayMidiHighWater() < r.router.getPlayMidiCapacity(),
               "a key event on every sample fits (" + juce::String ((int) r.router.getPlayMidiHighWater()) + " of "
                   + juce::String ((int) r.router.getPlayMidiCapacity()) + " bytes)");
    }
}

int main()
{
    failures += runArpRuleTests();
    playingTests();
    sampleOrderTests();
    holdAndChordTests();
    clockTests();
    chanceAndBlockSizeTests();
    enterAndShownTests();
    stuckNoteTests();
    randomSessionTests();
    reservationTests();

    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
