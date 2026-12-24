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
      - CHORD STEPS (v1.17.0): off, the pattern and the step keys play single notes, as before;
        on, each step and each step key plays the chord on its note, on its own channel, and
        lets go of all of it. Two neighbouring chords that share notes at GATE 100% keep the
        shared notes; a slide ends with exactly the new chord sounding, three voices not six;
        switching CHORD STEPS off, or stopping the sequencer, leaves nothing sounding; Diatonic
        follows KEY and SCALE on the steps; the header shows a step chord and clears on stop.
      - Harmony (v1.18.2): naming held notes (root position, inversions, no chord), spelling for
        the key (Bbmaj7 in F, A#m7b5 with SCALE off), roman numerals, the types each scale
        can make, FIND's key/scale map, the header line's words.
      - Scale-only chords (v1.18.2): with SCALE on, a key or step whose chord leaves the scale
        plays nothing and the display says silent; Diatonic and SCALE Off always play.
      - Held keys (v1.18.2): the router's snapshot of the keyboard keys down, with HOLD's.
      - No stuck notes (v1.18.3): CHORD, SCALE, KEY, STEPS, HOLD and MODE changed while keys, step
        keys and steps are down; once all are up and HOLD is off, nothing sounds (issues 176, 177).

    Build with CMake:  cmake --build build --target ChordTests; run it, it exits non-zero on failure.
*/
#include "plugin/MidiRouter.h"
#include "plugin/Harmony.h"
#include "gui/HarmonyText.h"
#include "gui/ScaleFinder.h"
#include "plugin/PlayingSynthesiser.h"
#include "plugin/NeonSynthProcessor.h"
#include <cstdio>
#include <map>
#include <memory>
#include <set>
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

    /** v1.18.2: the name Harmony gives `notes` (a function, not a lambda: MSVC rejects a lambda's
        default argument naming the scale enum). */
    juce::String nameOf (const std::vector<int>& notes, int key = 0, StepSequencer::Scale scale = StepSequencer::Scale::off)
    {
        return Harmony::chordName (Harmony::identify (notes.data(), (int) notes.size()), key, scale);
    }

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

    /** CHORD STEPS: a router driving its sequencer, keeping what the synth would hold, per
        channel and pitch, as juce::Synthesiser does (a note-on on a ringing note restarts it). */
    struct StepRig : Rig
    {
        std::map<int, std::set<int>> held;   // channel -> pitches sounding
        std::vector<juce::MidiMessage> all;  // every event since the last clear

        StepRig()
        {
            controls.chord = Chord::Type::major;
            controls.chordSteps = true;
            controls.sequencerOn = true;
            controls.sync = false;
            controls.gate = 0.5f;
        }

        void step (int index, int note, bool slide = false)
        {
            StepSequencer::Step s;
            s.on = true;
            s.note = note;
            s.slide = slide;
            sequencer.setStep (index, s);
        }

        /** Plays `samples` in blocks of 64, returns the events. */
        void run (int samples)
        {
            all.clear();
            for (int done = 0; done < samples; done += 64)
            {
                block();
                follow();
            }
        }

        /** Notes the last block's events: what sounds now, and every event since the last clear. */
        void follow()
        {
            for (const auto& m : sent)
            {
                all.push_back (m);
                if (m.isNoteOn())
                    held[m.getChannel()].insert (m.getNoteNumber());
                else if (m.isNoteOff())
                    held[m.getChannel()].erase (m.getNoteNumber());
            }
        }

        std::vector<int> ons (int channel) const
        {
            std::vector<int> out;
            for (const auto& m : all)
                if (m.isNoteOn() && m.getChannel() == channel)
                    out.push_back (m.getNoteNumber());
            return out;
        }

        /** One block with a keyboard key going down or up in it. */
        void playKey (int note, bool down)
        {
            key (note, down);
            follow();
        }

        /** One block with a step key going down or up at its start. */
        void playStepKey (int note, bool down)
        {
            router.pushStepKey (note, down ? 100 : 0);
            block();
            follow();
        }

        bool silent() const
        {
            for (const auto& [channel, pitches] : held)
                if (! pitches.empty())
                    return false;
            return true;
        }
    };

    /** v1.18.3: random keys, step keys and settings, then every key up, HOLD and the sequencer off:
        nothing may sound. Returns the first seed that leaves a note on, or -1. */
    int firstSeedWithAStuckNote (int seeds)
    {
        constexpr std::array types { Chord::Type::off, Chord::Type::diatonic, Chord::Type::major, Chord::Type::minor7 };
        constexpr int lowestNote = 60, numNotes = 5;   // few pitches, so that chords, keys and steps share them

        for (int seed = 0; seed < seeds; ++seed)
        {
            juce::Random random (seed);
            StepRig r;
            r.controls.rate = StepSequencer::Rate::thirtySecond;
            r.controls.tempo = 300.0f;
            for (int i = 0; i < 8; ++i)
                r.step (i, lowestNote + random.nextInt (numNotes), random.nextInt (4) == 0);

            std::array<bool, (size_t) numNotes> keyDown {};
            std::array<int, (size_t) numNotes> stepKeysDown {};   // the editor sends one note-off, when a pitch's last key comes up
            for (int action = 0; action < 120; ++action)
            {
                const auto n = (size_t) random.nextInt (numNotes);
                const int note = lowestNote + (int) n;
                switch (random.nextInt (12))
                {
                    case 0:  r.controls.hold = ! r.controls.hold; break;
                    case 1:  r.controls.chord = types[(size_t) random.nextInt ((int) types.size())]; break;
                    case 2:  r.controls.scale = random.nextBool() ? StepSequencer::Scale::major : StepSequencer::Scale::off; break;
                    case 3:  r.controls.key = random.nextInt (12); break;
                    case 4:  r.controls.chordSteps = ! r.controls.chordSteps; break;
                    case 5:  r.controls.sequencerOn = ! r.controls.sequencerOn; break;
                    case 6:  r.controls.sequencerMode = random.nextInt (3) == 0 ? MidiRouter::SequencerMode::replace : MidiRouter::SequencerMode::layer; break;
                    case 7: case 8: case 9:
                        keyDown[n] = ! keyDown[n];
                        r.playKey (note, keyDown[n]);
                        break;
                    default:
                        if (stepKeysDown[n] == 0 || (stepKeysDown[n] == 1 && random.nextInt (3) == 0))
                        {
                            ++stepKeysDown[n];
                            r.playStepKey (note, true);
                        }
                        else if (--stepKeysDown[n] == 0)
                            r.playStepKey (note, false);
                        break;
                }
                r.run (64 * random.nextInt (12));
            }

            for (int n = 0; n < numNotes; ++n)
            {
                if (keyDown[(size_t) n])
                    r.playKey (lowestNote + n, false);
                if (stepKeysDown[(size_t) n] > 0)
                    r.playStepKey (lowestNote + n, false);
            }
            r.controls.hold = false;
            r.controls.sequencerOn = false;
            r.run (64);
            if (! r.silent())
                return seed;
        }
        return -1;
    }

    constexpr int stepSamples = 6000;   // a 1/16 at 120 BPM and 48 kHz

    void setParameter (juce::AudioProcessor& p, const juce::String& id, float value)
    {
        for (auto* param : p.getParameters())
            if (auto* r = dynamic_cast<juce::RangedAudioParameter*> (param); r != nullptr && r->getParameterID() == id)
                r->setValueNotifyingHost (r->convertTo0to1 (value));
    }

    /** Each voice's note, by voice (-1 = silent). */
    std::vector<int> voiceNotes (const NeonSynthProcessor& p)
    {
        std::vector<int> notes;
        for (const auto& view : p.getVoiceViews())
            notes.push_back (view.note.load());
        return notes;
    }

    /** A processor playing Diatonic C major chords on its steps (sync off), blocks of `block`. */
    std::unique_ptr<NeonSynthProcessor> stepChordProcessor (const std::vector<StepSequencer::Step>& steps, int block,
                                                           float rateIndex = 1.0f, float tempo = 120.0f)
    {
        auto p = std::make_unique<NeonSynthProcessor>();
        setParameter (*p, "chord", 1.0f);
        setParameter (*p, "chordSteps", 1.0f);
        setParameter (*p, "seqSync", 0.0f);
        setParameter (*p, "seqRate", rateIndex);
        setParameter (*p, "seqTempo", tempo);
        setParameter (*p, "seqGate", 0.9f);
        setParameter (*p, "seqOn", 1.0f);
        for (int i = 0; i < StepSequencer::numSteps; ++i)
            p->setSequencerStep (i, i < (int) steps.size() ? steps[(size_t) i] : StepSequencer::Step {});
        p->setRateAndBufferSizeDetails (rate, block);
        p->prepareToPlay (rate, block);
        return p;
    }

    StepSequencer::Step stepOn (int note, bool slide = false)
    {
        StepSequencer::Step s;
        s.on = true;
        s.note = note;
        s.slide = slide;
        return s;
    }

    /** The notes the voice lights show. */
    std::multiset<int> heldVoices (const NeonSynthProcessor& p)
    {
        std::multiset<int> notes;
        for (const auto& view : p.getVoiceViews())
            if (const int note = view.note.load(); note >= 0)
                notes.insert (note);
        return notes;
    }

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

    // ── CHORD STEPS (v1.17.0) ───────────────────────────────────────────────
    constexpr int seq = StepSequencer::midiChannel;
    constexpr int pads = StepSequencer::stepKeyChannel;
    {
        StepRig r;
        r.controls.chordSteps = false;
        r.step (0, 60);
        r.run (stepSamples);
        check (r.ons (seq) == std::vector<int> { 60 }, "STEPS off: a step plays its note alone, as before");
    }
    {
        StepRig r;
        r.step (0, 60);
        r.run (stepSamples);
        check (r.ons (seq) == std::vector<int> { 60, 64, 67 }, "STEPS on: a step plays the chord on its note, on channel 16");
        const auto shown = r.router.getChordShown();
        check (shown.type == T::major && shown.notes.note[0] == 60, "the header shows the step's chord");
        check (r.silent(), "the gate ends the whole chord");
        r.controls.sequencerOn = false;
        r.run (64);
        check (r.router.getChordShown().type == T::off, "stopping the sequencer clears the header");
    }
    {
        StepRig r;
        r.controls.chord = T::diatonic;
        r.controls.gate = 1.0f;
        r.step (0, 60);
        r.step (1, 57);
        r.run (stepSamples + stepSamples / 2);
        check (r.held[seq] == std::set<int> { 57, 60, 64 }, "GATE 100%: C to Am keeps the shared C and E sounding");
        r.controls.chordSteps = false;
        r.run (2 * stepSamples);
        check (r.silent(), "STEPS switched off mid-chord: every note still ends");
    }
    {
        StepRig r;
        r.controls.gate = 1.0f;   // step 1's note-off comes after step 2's note-on
        r.step (0, 60);
        r.step (1, 62);
        r.run (stepSamples / 2);
        r.controls.chordSteps = false;   // while step 1's chord sounds
        r.run (stepSamples);
        check (r.ons (seq) == std::vector<int> { 62 } && r.held[seq] == std::set<int> { 62 },
               "STEPS off while a chord sounds: the chord ends, the next step plays its note alone");
    }
    {
        StepRig r;
        r.controls.chord = T::diatonic;
        r.controls.key = 2;
        r.controls.scale = StepSequencer::Scale::dorian;
        r.step (0, 62);
        r.step (1, 67);
        r.run (2 * stepSamples);
        check (r.ons (seq) == std::vector<int> { 62, 65, 69, 67, 71, 74 }, "Diatonic in D Dorian on the steps: Dm, then G");
    }
    {
        StepRig r;
        r.controls.gate = 1.0f;
        r.step (0, 60);
        r.step (1, 60);
        r.run (stepSamples + stepSamples / 2);
        check (r.held[seq] == std::set<int> { 60, 64, 67 }, "the same root twice at GATE 100%: the chord sounds again");
        r.controls.sequencerOn = false;
        r.run (64);
        check (r.silent(), "stopping the sequencer leaves nothing sounding");
    }
    {
        StepRig r;
        r.controls.sequencerOn = false;
        r.router.pushStepKey (60, 100);
        r.run (64);
        check (r.ons (pads) == std::vector<int> { 60, 64, 67 }, "a step key plays the chord, on its own channel");
        r.router.pushStepKey (64, 100);
        r.run (64);
        check (r.held[pads] == std::set<int> { 60, 64, 67, 68, 71 }, "a second step key adds its own chord (pads), sharing E");
        r.router.pushStepKey (60, 0);
        r.run (64);
        check (r.held[pads] == std::set<int> { 64, 68, 71 }, "letting go of the first keeps the second whole");
        r.router.pushStepKey (64, 0);
        r.run (64);
        check (r.silent(), "letting go of both ends everything");
    }
    {
        // Two step keys on one pitch (StepKeys sends one note-off, when the last of them is up).
        StepRig r;
        r.controls.sequencerOn = false;
        r.router.pushStepKey (60, 100);
        r.router.pushStepKey (60, 100);
        r.run (64);
        r.router.pushStepKey (60, 0);
        r.run (64);
        check (r.silent(), "two step keys on one root: the one note-off ends the chord");
    }
    {
        StepRig r;
        r.controls.chordSteps = false;
        r.controls.sequencerOn = false;
        r.router.pushStepKey (60, 100);
        r.run (64);
        check (r.ons (pads) == std::vector<int> { 60 }, "STEPS off: a step key plays its note alone, as before");
    }
    {
        // Through the processor, with real voices: a slide moves each voice of the chord.
        auto p = std::make_unique<NeonSynthProcessor>();
        setParameter (*p, "chord", 1.0f);   // Diatonic, C major (SCALE Off)
        setParameter (*p, "chordSteps", 1.0f);
        setParameter (*p, "seqSync", 0.0f);
        setParameter (*p, "seqOn", 1.0f);
        StepSequencer::Step c;   c.on = true; c.note = 60; c.slide = true;
        StepSequencer::Step am;  am.on = true; am.note = 57;
        StepSequencer::Step off;
        p->setSequencerStep (0, c);
        p->setSequencerStep (1, am);
        for (int i = 2; i < StepSequencer::numSteps; ++i)
            p->setSequencerStep (i, off);
        p->setRateAndBufferSizeDetails (rate, 64);
        p->prepareToPlay (rate, 64);
        juce::AudioBuffer<float> buffer (2, 64);
        juce::MidiBuffer midi;
        const auto play = [&] (int samples) { for (int done = 0; done < samples; done += 64) p->processBlock (buffer, midi); };
        play (stepSamples / 4);
        check (heldVoices (*p) == std::multiset<int> { 60, 64, 67 }, "processor: step 1 plays C E G");
        play (stepSamples);
        check (heldVoices (*p) == std::multiset<int> { 57, 60, 64 }, "processor: the slide to Am holds A C E on three voices, not six");
    }
    {
        // A rising slide whose targets are the old chord's own notes: C E G to E G# B (with the
        // scale off, E's Diatonic triad in C major is Em, so this uses Major).
        auto p = stepChordProcessor ({ stepOn (60, true), stepOn (64) }, 64);
        setParameter (*p, "chord", 2.0f);   // Major
        juce::AudioBuffer<float> buffer (2, 64);
        juce::MidiBuffer midi;
        const auto play = [&] (int samples) { for (int done = 0; done < samples; done += 64) p->processBlock (buffer, midi); };
        play (stepSamples / 4);
        const auto before = voiceNotes (*p);
        play (stepSamples);
        const auto after = voiceNotes (*p);
        std::multiset<std::pair<int, int>> moves;
        for (size_t v = 0; v < before.size(); ++v)
            if (before[v] >= 0 || after[v] >= 0)
                moves.insert ({ before[v], after[v] });
        check (moves == std::multiset<std::pair<int, int>> { { 60, 64 }, { 64, 68 }, { 67, 71 } },
               "processor: a rising slide moves C to E, E to G#, G to B, each voice once");
    }
    {
        // Two slides in one 4096-sample block (1/32 at 240 BPM: 1500 samples a step): C to D to G.
        auto p = stepChordProcessor ({ stepOn (60, true), stepOn (62, true), stepOn (55) }, 4096, 2.0f, 240.0f);
        setParameter (*p, "chord", 2.0f);   // Major
        juce::AudioBuffer<float> buffer (2, 4096);
        juce::MidiBuffer midi;
        p->processBlock (buffer, midi);
        check (heldVoices (*p) == std::multiset<int> { 55, 59, 62 },
               "processor: two slides in one block end on G B D, three voices and no stray attack");
    }
    {
        // STEPS switched on while a single note is sliding: its voice moves to the chord's first
        // note, and the others start; nothing piles onto one voice.
        auto p = stepChordProcessor ({ stepOn (60, true), stepOn (62) }, 64);
        setParameter (*p, "chord", 2.0f);   // Major
        setParameter (*p, "chordSteps", 0.0f);
        juce::AudioBuffer<float> buffer (2, 64);
        juce::MidiBuffer midi;
        const auto play = [&] (int samples) { for (int done = 0; done < samples; done += 64) p->processBlock (buffer, midi); };
        play (stepSamples / 4);
        setParameter (*p, "chordSteps", 1.0f);
        play (stepSamples);
        check (heldVoices (*p) == std::multiset<int> { 62, 66, 69 }, "processor: STEPS on mid-slide: D F# A all sound");
    }


    //==========================================================================
    std::printf ("\nHarmony (v1.18.2): naming, spelling, numerals, what a scale can make\n");
    {
        using Sc = StepSequencer::Scale;
        const auto romanOf = [] (const std::vector<int>& notes, int key, StepSequencer::Scale scale)
        { return Harmony::roman (Harmony::identify (notes.data(), (int) notes.size()), key, scale); };

        check (nameOf ({ 57, 60, 64, 67 }) == "Am7", "A C E G is Am7");
        check (nameOf ({ 48, 52, 55, 57 }) == "Am7/C", "C E G A (C in the bass) is Am7/C");
        check (nameOf ({ 60, 64, 67 }) == "C" && nameOf ({ 64, 67, 72 }) == "C/E", "C E G is C; E G C is C/E");
        check (nameOf ({ 60, 62, 67 }) == "Csus2" && nameOf ({ 67, 72, 74 }) == "Gsus4", "the bass decides sus2 against sus4");
        check (nameOf ({ 60, 61, 62 }).isEmpty() && nameOf ({ 60, 67 }).isEmpty() && nameOf ({ 60 }).isEmpty(),
               "a cluster, a fifth and a single note make no chord");
        check (nameOf ({ 46, 50, 53, 57 }, 5, Sc::major) == "Bbmaj7", "Bb D F A in F Major is Bbmaj7 (flats)");
        check (nameOf ({ 58, 61, 64, 68 }) == "A#m7b5", "SCALE off spells sharps: A#m7b5");
        check (nameOf ({ 62, 65, 69 }, 2, Sc::naturalMinor) == "Dm" && Harmony::spell (10, 2, Sc::naturalMinor) == "Bb",
               "D Natural minor writes flats");
        check (Harmony::keyName (10, Sc::major) == "Bb Major" && Harmony::keyName (0, Sc::off) == "C Major", "key names");
        check (romanOf ({ 57, 60, 64, 67 }, 0, Sc::major) == "vi7", "Am7 in C Major is vi7");
        check (romanOf ({ 67, 71, 74, 77 }, 0, Sc::major) == "V7", "G7 in C Major is V7");
        check (romanOf ({ 71, 74, 77, 81 }, 0, Sc::major) == juce::String (juce::CharPointer_UTF8 ("vii\xc3\xb8" "7")), "Bm7b5 in C Major is vii half-dim 7");
        check (romanOf ({ 60, 64, 67 }, 9, Sc::naturalMinor) == "III", "C in A Natural minor is III");
        check (romanOf ({ 60, 64, 67 }, 0, Sc::majorPentatonic).isEmpty(), "no numerals in a pentatonic scale");
        check (! Harmony::scaleCanMake (Chord::Type::aug, Sc::major) && ! Harmony::scaleCanMake (Chord::Type::dim7, Sc::major)
                   && Harmony::scaleCanMake (Chord::Type::minor7flat5, Sc::major),
               "Major cannot make Aug or Dim 7 on any root, but can make Min7b5");
        check (! Harmony::scaleCanMake (Chord::Type::add9, Sc::harmonicMinor) && Harmony::scaleCanMake (Chord::Type::dim7, Sc::harmonicMinor),
               "Harmonic minor: no Add 9, but Dim 7");
        check (Harmony::scaleCanMake (Chord::Type::aug, Sc::wholeTone) && ! Harmony::scaleCanMake (Chord::Type::major, Sc::wholeTone),
               "Whole tone makes only Aug");
        check (Harmony::scaleCanMake (Chord::Type::aug, Sc::off) && Harmony::scaleCanMake (Chord::Type::diatonic, Sc::major),
               "SCALE off and Diatonic never grey anything");

        const auto map = ScaleFinder::scalesWith ((1 << 0) | (1 << 4) | (1 << 7));   // C E G
        const auto has = [&map] (int key, StepSequencer::Scale scale) { return map[(size_t) ((int) scale - 1) * 12 + (size_t) key]; };
        check (has (0, Sc::major) && has (5, Sc::major) && has (7, Sc::major) && has (0, Sc::lydian) && has (0, Sc::mixolydian)
                   && ! has (2, Sc::major) && ! has (0, Sc::naturalMinor),
               "FIND: C E G fits C, F and G Major, C Lydian, C Mixolydian; not D Major or C minor");
        check (ScaleFinder::scalesWith (0).none() && ScaleFinder::scalesWith (0xfff).none(), "FIND: nothing held, or all 12 notes, light nothing");

        HarmonyText::Inputs in;
        in.held = { 57, 60, 64, 67 };
        in.numHeld = 4;
        in.scale = Sc::major;
        check (HarmonyText::plainText (HarmonyText::build (in)) == "Am7: A3 C4 E4 G4   vi7 in C Major", "header: Am7 held in C Major");
        in.held = { 61, 65, 68 };
        in.numHeld = 3;
        in.key = 5;   // F Major: Db F Ab
        check (HarmonyText::plainText (HarmonyText::build (in)) == "Db: Db4 F4 Ab4   Db Ab not in F Major", "header: notes outside the scale named");
        in.chordSetting = Chord::Type::major;
        in.chord.type = Chord::Type::major;
        in.chord.notes = Chord::build (Chord::Type::major, 62, 0, Sc::major);
        in.chord.silent = true;
        in.key = 0;
        check (HarmonyText::plainText (HarmonyText::build (in)) == "D: D4 F#4 A4   Major triad not in C Major: silent", "header: a silenced chord says why");
        in.chord.silent = false;
        in.chord.type = Chord::Type::diatonic;
        in.chordSetting = Chord::Type::diatonic;
        in.chord.notes = Chord::build (Chord::Type::diatonic, 60, 0, Sc::off);
        in.chord.played = in.chord.notes.count;
        in.scale = Sc::off;
        check (HarmonyText::plainText (HarmonyText::build (in)) == "C: C4 E4 G4   Diatonic, SCALE off, using C Major", "header: Diatonic with SCALE off says so");
        check (Chord::typeNames()[2] == "Major triad" && Chord::typeNames()[8] == "Dom 7" && Chord::typeNames().size() == Chord::numTypes,
               "CHORD's labels cannot be read as SCALE's, and there are still 14");
    }

    std::printf ("\nScale-only chords and held keys (v1.18.2)\n");
    {
        Rig rig;
        rig.controls.chord = Chord::Type::major;
        rig.controls.scale = StepSequencer::Scale::major;
        rig.key (62, true);   // D major is not in C Major
        check (rig.notes (true).empty() && rig.router.getChordShown().silent && rig.router.getChordShown().type == Chord::Type::major,
               "SCALE on: D's Major triad (F#) plays nothing, and the display says silent");
        rig.key (62, false);
        check (rig.notes (false).empty() && rig.router.getChordShown().type == Chord::Type::off, "letting go of it sends nothing and clears the display");
        rig.key (60, true);
        check (rig.notes (true) == std::vector<int> { 60, 64, 67 } && ! rig.router.getChordShown().silent, "C's triad fits, and plays");
        rig.key (60, false);
        rig.controls.chord = Chord::Type::diatonic;
        rig.key (62, true);
        check (rig.notes (true) == std::vector<int> { 62, 65, 69 }, "Diatonic always fits: D gives D F A");
        rig.key (62, false);
        rig.controls.chord = Chord::Type::major;
        rig.controls.scale = StepSequencer::Scale::off;
        rig.key (62, true);
        check (rig.notes (true) == std::vector<int> { 62, 66, 69 }, "SCALE off: D's Major triad plays as before");
        rig.key (62, false);

        std::array<int, 16> held {};
        rig.controls.chord = Chord::Type::off;
        rig.key (64, true);
        rig.key (48, true);
        check (rig.router.getHeldKeys (held) == 2 && held[0] == 48 && held[1] == 64, "held keys: C3 and E4, bottom up");
        rig.controls.hold = true;
        rig.key (64, false);
        check (rig.router.getHeldKeys (held) == 2, "HOLD keeps a let-go key in the held set");
        rig.controls.hold = false;
        rig.block();
        rig.key (48, false);
        check (rig.router.getHeldKeys (held) == 0, "HOLD off and the last key up: none held");

        StepRig steps;
        steps.controls.scale = StepSequencer::Scale::major;
        steps.step (0, 62);   // D: its Major triad leaves C Major
        steps.step (1, 60);
        steps.run (6000);
        const auto ons = steps.ons (StepSequencer::midiChannel);
        check (std::find (ons.begin(), ons.end(), 62) == ons.end() && std::find (ons.begin(), ons.end(), 66) == ons.end()
                   && std::find (ons.begin(), ons.end(), 64) != ons.end(),
               "CHORD STEPS: the D step is silent, the C step plays C E G");
    }

    std::printf ("\nNo stuck notes when the settings change under a held key (v1.18.3)\n");
    {
        using Scale = StepSequencer::Scale;
        {
            StepRig r;   // issue 176
            r.controls.sequencerOn = false;
            r.controls.hold = true;
            for (const int note : { 60, 62 })
            {
                r.playKey (note, true);
                r.playKey (note, false);
            }
            r.controls.chord = Chord::Type::off;
            r.playKey (60, true);
            r.playKey (60, false);
            check (r.held[MidiRouter::keyboardChannel] == std::set<int> { 60, 62, 66, 69 }, "HOLD keeps D's chord and the plain C tapped after CHORD went off");
            r.controls.hold = false;
            r.run (64);
            check (r.silent(), "HOLD off ends the plain C too, though C was a chord's root before");
        }
        {
            StepRig r;   // the other way round: a plain key, then the same key as a chord SCALE keeps silent
            r.controls.sequencerOn = false;
            r.controls.hold = true;
            r.controls.chord = Chord::Type::off;
            r.playKey (62, true);
            r.playKey (62, false);
            r.controls.chord = Chord::Type::major;
            r.controls.scale = Scale::major;
            r.playKey (62, true);
            r.playKey (62, false);
            r.controls.hold = false;
            r.run (64);
            check (r.silent(), "a plain D that HOLD keeps, pressed again on a silent chord: HOLD off ends it");
        }
        {
            StepRig r;   // issue 177
            r.controls.sequencerOn = false;
            r.controls.scale = Scale::major;
            r.playStepKey (62, true);   // D's Major triad is not in C Major
            check (r.silent(), "a step key whose chord leaves SCALE is silent");
            r.controls.chordSteps = false;
            r.playStepKey (62, false);
            r.controls.chordSteps = true;
            r.controls.key = 2;
            r.playStepKey (62, true);
            check (r.held[MidiRouter::stepKeyChannel] == std::set<int> { 62, 66, 69 }, "the same step key in D Major plays D F# A");
            r.playStepKey (62, false);
            check (r.silent(), "and they end with the key, though STEPS was off when the silent one came up");
        }
        {
            StepRig r;   // the same on the sequencer's own steps
            r.controls.scale = Scale::major;
            r.step (0, 62);
            r.step (2, 62);
            r.run (stepSamples / 4);
            r.controls.chordSteps = false;   // within the silent step's gate
            r.run (stepSamples);
            r.controls.chordSteps = true;
            r.controls.key = 2;
            r.run (stepSamples);
            check (r.held[StepSequencer::midiChannel] == std::set<int> { 62, 66, 69 }, "a silent step's next pass in D Major plays D F# A");
            r.run (stepSamples);
            check (r.silent(), "and they end with the step's gate, though STEPS was off when the silent one ended");
        }
        const int stuck = firstSeedWithAStuckNote (2000);
        if (stuck >= 0)
            std::printf ("        seed %d leaves a note on\n", stuck);
        check (stuck < 0, "2000 random plays of keys, step keys and settings: every key up and HOLD off, nothing sounds");
    }

    std::printf (failures == 0 ? "\nALL PASSED (0 failures)\n" : "\nFAILED (%d failures)\n", failures);
    return failures == 0 ? 0 : 1;
}
