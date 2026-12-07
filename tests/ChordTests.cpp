// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    CHORD (v1.16.2): plugin/Chord.h and the MIDI router's chord path, with no processor.

      - Every type builds its intervals over the root; Off is the root alone; the list has 14
        names in the parameter's order.
      - Diatonic stacks thirds in KEY and SCALE (C major: C, D, B give C, Dm, Bdim; SCALE Off
        means major), and the names read as the triad it made.
      - Through the router: one key plays the chord's notes at the key's sample; a second key
        releases the first chord and plays its own (newest wins); letting go of an older key
        does nothing; letting go of the sounding root ends the chord; a key that shares a note
        with the new chord never cuts it off.
      - VOICES below the chord's size drops the top notes, and the display says how many play.
      - HOLD holds the chord until a new key, and HOLD off ends it.
      - Off: the router passes the key through as before; in Replace mode keys make no chord.

    Build with CMake:  cmake --build build --target ChordTests; run it, it exits non-zero on failure.
*/
#include "plugin/MidiRouter.h"
#include <cstdio>
#include <vector>

namespace
{
    int failures = 0;

    void check (bool condition, const char* what)
    {
        std::printf ("  %s  %s\n", condition ? "PASS" : "FAIL", what);
        if (! condition)
            ++failures;
    }

    constexpr double rate = 48000.0;

    struct Rig
    {
        StepSequencer sequencer;
        PlayingSynthesiser synth;
        MidiRouter router { sequencer, synth };
        MidiRouter::Controls controls;
        std::vector<juce::MidiMessage> sent;

        Rig()
        {
            sequencer.prepare (rate);
            router.prepare();
            controls.sampleRate = rate;
            controls.chord = Chord::Type::major7;
        }

        void block (const juce::MidiBuffer& input = {})
        {
            sent.clear();
            for (const auto event : router.buildPlayMidi (input, 64, controls, nullptr))
                sent.push_back (event.getMessage());
        }

        void key (int note, bool down)
        {
            juce::MidiBuffer in;
            in.addEvent (down ? juce::MidiMessage::noteOn (1, note, (juce::uint8) 100) : juce::MidiMessage::noteOff (1, note), 10);
            block (in);
        }

        std::vector<int> notes (bool on) const
        {
            std::vector<int> out;
            for (const auto& m : sent)
                if (on ? m.isNoteOn() : m.isNoteOff())
                    out.push_back (m.getNoteNumber());
            return out;
        }
    };

    bool same (const Chord::Notes& n, const std::vector<int>& expected)
    {
        if (n.count != (int) expected.size())
            return false;
        for (int i = 0; i < n.count; ++i)
            if (n.note[(size_t) i] != expected[(size_t) i])
                return false;
        return true;
    }
}

int main()
{
    std::printf ("Chord.h\n");
    using T = Chord::Type;
    using S = StepSequencer::Scale;
    check (Chord::typeNames().size() == Chord::numTypes && Chord::typeNames()[11] == "Min7b5", "14 names, in the parameter's order");
    check (same (Chord::build (T::off, 60, 0, S::off), { 60 }), "Off: the root alone");
    check (same (Chord::build (T::major, 60, 0, S::off), { 60, 64, 67 }), "Major: C E G");
    check (same (Chord::build (T::minor7flat5, 60, 0, S::off), { 60, 63, 66, 70 }), "Min7b5: C Eb Gb Bb");
    check (same (Chord::build (T::add9, 60, 0, S::off), { 60, 64, 67, 74 }), "Add9: C E G D5");
    check (same (Chord::build (T::major7, 120, 0, S::off), { 120, 124, 127 }), "notes above 127 are left out");
    check (same (Chord::build (T::diatonic, 62, 0, S::major), { 62, 65, 69 }), "Diatonic, C major: D gives D F A");
    check (same (Chord::build (T::diatonic, 71, 0, S::off), { 71, 74, 77 }), "Diatonic, SCALE Off = major: B gives B D F");
    check (Chord::name (T::diatonic, Chord::build (T::diatonic, 62, 0, S::major)) == "Dm", "Diatonic names the triad: Dm");
    check (Chord::name (T::diatonic, Chord::build (T::diatonic, 71, 0, S::major)) == "Bdim", "... and Bdim");
    check (Chord::name (T::major7, Chord::build (T::major7, 60, 0, S::off)) == "Cmaj7", "Cmaj7");

    std::printf ("\nThe router\n");
    {
        Rig r;
        r.key (60, true);
        check (r.notes (true) == std::vector<int> { 60, 64, 67, 71 }, "one key plays the chord");
        bool atKey = true;
        for (const auto& m : r.sent) atKey = atKey && m.getChannel() == MidiRouter::keyboardChannel;
        check (atKey, "on the keyboard's channel");
        auto shown = r.router.getChordShown();
        check (shown.type == T::major7 && shown.played == 4 && shown.notes.note[0] == 60, "the display has it");

        r.key (57, true);   // A: Amaj7 shares no... A C# E G#
        check (r.notes (false) == std::vector<int> { 60, 64, 67, 71 } && r.notes (true) == std::vector<int> { 57, 61, 64, 68 },
               "a new key releases the chord and plays its own");
        r.key (60, false);
        check (r.sent.empty(), "letting go of the older key does nothing (E stays)");
        r.key (57, false);
        check (r.notes (false) == std::vector<int> { 57, 61, 64, 68 }, "letting go of the root ends the chord");
        check (r.router.getChordShown().type == T::off, "the display clears");
    }
    {
        Rig r;
        r.controls.voiceLimit = 3;
        r.key (60, true);
        check (r.notes (true) == std::vector<int> { 60, 64, 67 }, "VOICES 3: the top note drops");
        const auto shown = r.router.getChordShown();
        check (shown.played == 3 && shown.notes.count == 4, "the display says 3 of 4 play");
    }
    {
        Rig r;
        r.controls.hold = true;
        r.block();
        r.key (60, true);
        r.key (60, false);
        check (r.sent.empty(), "HOLD keeps the chord after the key is up");
        r.key (62, true);
        check (r.notes (false).size() == 4 && r.notes (true).front() == 62, "a new key replaces the held chord");
        r.key (62, false);
        r.controls.hold = false;
        r.block();
        check (r.notes (false) == std::vector<int> { 62, 66, 69, 73 }, "HOLD off ends it");
    }
    {
        Rig r;
        r.controls.chord = T::off;
        r.key (60, true);
        check (r.notes (true) == std::vector<int> { 60 }, "Off: one key, one note");
        r.controls.chord = T::major;
        r.key (60, false);
        check (r.notes (false) == std::vector<int> { 60 }, "a key pressed under Off still lets go of its note");
    }
    {
        Rig r;
        r.controls.sequencerOn = true;
        r.controls.sequencerMode = MidiRouter::SequencerMode::replace;
        r.key (60, true);
        check (r.notes (true).empty(), "Replace mode: keys make no chord");
    }

    std::printf (failures == 0 ? "\nALL PASSED (0 failures)\n" : "\nFAILED (%d failures)\n", failures);
    return failures == 0 ? 0 : 1;
}
