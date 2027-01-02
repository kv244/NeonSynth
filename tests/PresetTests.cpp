// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    Presets (v1.11.0): PresetManager (.h, .cpp), FactoryPresets.h, PresetBar (.h, .cpp) and the host program list.

      - The factory data: 24 presets (v1.12.0 appended 8), unique names, known categories, every parameter ID real and
        every value inside its range, patterns of 16 valid steps (a slide always into a step that
        plays), CHOP text of 16 steps.
      - Every factory preset loads: each parameter at the preset's value or its default, the
        built-in pad, the pattern; and renders finite, under the output soft clipper (-6 dBFS),
        and ends in silence (a sequenced one once its sequencer is stopped). The table printed
        gives each preset's peak, for the listening pass.
      - Save then load gives back the session (parameters, pattern with tie and slide, CHOP, the
        embedded sample); the file is the session's XML with "category" and "preset"; a category
        that is not one of ours is dropped; the window's view settings are kept across a load.
      - The user folder is created on the first save, listed sorted; previous and next run
        through the factory bank, then the user's presets, and wrap; a damaged file is skipped.
      - Programs: 24 names, setCurrentProgram loads, the host is told (programChanged) on the
        message thread, and a restored session reports the same program (so a VST3 host's own
        copy of the program number does not load a preset over it).
      - Broken preset files are refused and change nothing.
      - The preset bar: its controls, its menu (factory by category, the user's presets), and
        stepping through it; it paints. v1.15.0, with a display (xvfb-run on Linux): the menu opened
        from the name and a user preset chosen in it, the hint, SAVE's window (trimmed name,
        category, CANCEL, an empty name), the replace question, the warnings for a damaged preset
        and a failed save, and Load a preset file... through JUCE's own chooser (skipped where the
        chooser is the system's).

    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target PresetTests
    Run the resulting PresetTests executable; it exits non-zero on failure.
*/
#include "PresetTestHelpers.h"
#include "DesktopWindowSupport.h"
#include <cmath>
#include <cstdio>
#include <map>
#include <set>

using namespace presettest;

namespace
{
    //==========================================================================
    void testFactoryData()
    {
        std::printf ("Factory data\n");
        NeonSynthProcessor p;
        const auto& presets = FactoryPresets::all();
        check (presets.size() == (size_t) PresetManager::numFactoryPresets, "160 factory presets (16 until v1.12.0, then appended)");

        std::set<juce::String> names;
        bool categoriesKnown = true, idsKnown = true, valuesInRange = true, patternsValid = true, slidesPlay = true, chopValid = true,
             harmonicsValid = true, customHasHarmonics = true, depthsValid = true, diatonicHasScale = true;
        juce::String problem;
        for (const auto& preset : presets)
        {
            names.insert (juce::String (preset.name).toLowerCase());
            categoriesKnown = categoriesKnown && PresetManager::validCategory (preset.category) == preset.category;
            for (const auto& [id, value] : preset.values)
            {
                auto* parameter = findParameter (p, id);
                if (parameter == nullptr)
                {
                    idsKnown = false;
                    problem << preset.name << ": no parameter " << id << "; ";
                    continue;
                }
                const auto range = parameter->getNormalisableRange();
                if (! (value >= range.start && value <= range.end))
                {
                    valuesInRange = false;
                    problem << preset.name << ": " << id << " = " << value << " is outside its range; ";
                }
            }
            if (preset.pattern != nullptr)
            {
                const auto steps = PresetManager::parsePattern (preset.pattern);
                patternsValid = patternsValid && steps.size() == (size_t) StepSequencer::numSteps;
                for (size_t i = 0; i < steps.size(); ++i)
                {
                    patternsValid = patternsValid && steps[i].valid;
                    // The contract: a slide overlaps the next step's note, so that step must play.
                    if (steps[i].slide)
                        slidesPlay = slidesPlay && steps[i].on && steps[(i + 1) % steps.size()].on;
                }
            }
            if (preset.chop != nullptr)
                chopValid = chopValid && juce::String (preset.chop).length() == 16 && juce::String (preset.chop).containsOnly ("01");
            if (preset.harmonics != nullptr)
                harmonicsValid = harmonicsValid && PresetManager::parseHarmonics (preset.harmonics).has_value();
            if (preset.chopDepths != nullptr)
                depthsValid = depthsValid && PresetManager::parseChopDepths (preset.chopDepths).has_value();
            bool custom = false;
            for (const auto& [id, value] : preset.values)
                custom = custom || (juce::String (id) == "custom" && value > 0.5f);
            customHasHarmonics = customHasHarmonics && custom == (preset.harmonics != nullptr);
            // v1.17.0: a preset without a scale keeps the user's KEY and SCALE, so CHORD Diatonic
            // (whose chords come from them) must bring its own.
            bool diatonic = false, hasScale = false;
            for (const auto& [id, value] : preset.values)
            {
                diatonic = diatonic || (juce::String (id) == "chord" && juce::roundToInt (value) == 1);
                hasScale = hasScale || (juce::String (id) == "seqScale" && juce::roundToInt (value) != 0);
            }
            diatonicHasScale = diatonicHasScale && (! diatonic || hasScale);
        }
        if (problem.isNotEmpty())
            std::printf ("        %s\n", problem.toRawUTF8());
        check (names.size() == presets.size(), "the names are unique");
        check (categoriesKnown, "every category is one of Bass, Lead, Pad, Keys, Sequence, Percussion, FX");
        check (idsKnown, "every parameter a preset sets exists");
        check (valuesInRange, "every value is inside its parameter's range");
        check (patternsValid, "every pattern has 16 valid steps");
        check (slidesPlay, "every slide is on a playing step and slides into one");
        check (chopValid, "every CHOP pattern has 16 steps of 0 and 1");
        check (harmonicsValid, "every harmonics list parses (k 1..32 once each, level 0..1, phase 0..2 pi)");
        check (customHasHarmonics, "a preset sets harmonics exactly when it turns CUSTOM on");
        check (diatonicHasScale, "every CHORD Diatonic preset sets its own SCALE (v1.17.0: a preset without one keeps the user's)");
        check (depthsValid, "every CHOP depth list has 16 numbers from 0 to 15");
        check (PresetManager::parseChopDepths ("0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15").has_value()
                   && ! PresetManager::parseChopDepths ("0 1 2").has_value() && ! PresetManager::parseChopDepths ("0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 16").has_value()
                   && ! PresetManager::parseChopDepths ("a b c d e f g h i j k l m n o p").has_value(),
               "the depth notation: 16 numbers 0..15, anything else refused");

        const auto parsed = PresetManager::parseHarmonics ("1:1 3:0.5@1.5");
        check (parsed.has_value() && parsed->levels[0] == 1.0f && parsed->levels[2] == 0.5f && parsed->phases[2] == 1.5f
                   && parsed->levels[1] == 0.0f && parsed->phases[0] == 0.0f,
               "the harmonics notation: 1:1 3:0.5@1.5 sets harmonic 1 and harmonic 3 (phase 1.5), the rest 0");
        check (! PresetManager::parseHarmonics ("0:1").has_value() && ! PresetManager::parseHarmonics ("33:1").has_value()
                   && ! PresetManager::parseHarmonics ("1:1.5").has_value() && ! PresetManager::parseHarmonics ("1:1 1:0.5").has_value()
                   && ! PresetManager::parseHarmonics ("1:1@7").has_value() && ! PresetManager::parseHarmonics ("x").has_value()
                   && ! PresetManager::parseHarmonics ("").has_value(),
               "a harmonic out of 1..32, a level above 1, a repeat, a phase past 2 pi, or junk is refused");

        const auto step = PresetManager::parseStep ("-D#3:90/");
        check (! step.on && step.note == 51 && step.velocity == 90 && step.slide && ! step.tie && step.valid,
               "the pattern notation: -D#3:90/ is an off step, MIDI 51, velocity 90, sliding");
        check (PresetManager::parseStep ("C-1:1~").note == 0 && PresetManager::parseStep ("C-1:1~").tie
                   && PresetManager::parseStep ("G9:127").note == 127 && ! PresetManager::parseStep ("H2").valid,
               "C-1 is 0, G9 is 127, a tie is ~, H2 is not a note");

        // v1.16.5: "?chance" before the tie / slide mark; absent = 100%.
        const auto chanced = PresetManager::parseStep ("E4:90?60/");
        check (chanced.valid && chanced.note == 64 && chanced.velocity == 90 && chanced.chance == 60 && chanced.slide
                   && PresetManager::parseStep ("E4:90").chance == 100 && PresetManager::parseStep ("C3?0~").chance == 0
                   && PresetManager::parseStep ("C3?0~").tie,
               "the pattern notation: E4:90?60/ plays 60% of the time and slides; no ? is 100%");
        check (! PresetManager::parseStep ("C3:90?101").valid && ! PresetManager::parseStep ("C3:90?").valid
                   && ! PresetManager::parseStep ("C3:90?x").valid && ! PresetManager::parseStep ("C3:90?-5").valid,
               "a chance above 100, empty or not a number is refused");
    }

    //==========================================================================
    /** What to play for each preset: a phrase that suits it (see each description). */
    std::vector<int> notesFor (const juce::String& name)
    {
        static const std::map<juce::String, std::vector<int>> notes
        {
            { "Glass Bell", { 84, 88, 91 } }, { "Comb Chime", { 60, 64, 67 } }, { "Marimba Chop", { 60, 64, 67 } },
            { "Warm Sub", { 36 } }, { "Folded Growl", { 36 } }, { "Chopped Lead", { 60 } },
            { "Sampled Pad", { 48, 55, 60, 64 } }, { "Shimmer Cloud", { 60, 67, 72 } }, { "Frozen Cloud", { 48, 55, 60 } },
            { "Wind Sweep", { 36 } }, { "Gale", { 36, 43 } }, { "Drifting Cloud", { 48, 55, 60 } },
            // v1.12.0: chords where the preset is played in chords; NAIVE ones high, where they alias
            { "Drawbar Organ", { 48, 60, 64, 67 } }, { "Square Ladder", { 60, 67, 72 } }, { "Octave Stack", { 36 } },
            { "Hollow Reed", { 60 } }, { "Phase Matters", { 48 } }, { "Aliased Arcade", { 84, 88, 91 } },
            { "Vowel Ah", { 48, 55, 60 } }, { "Fold-back Siren", { 84 } },
            { "Tubular Bells", { 72 } }, { "Orchestra Hit", { 60, 64, 67, 72 } }, { "Swelling Brass Pad", { 48, 55, 60, 64 } },
            { "Ring Clang", { 60 } }, { "Fixed Robot", { 48, 55 } }, { "FM Electric Piano", { 60, 64, 67 } }, { "FM Bass", { 36 } },
            { "FM Brass", { 55, 60, 64 } }, { "Warm Console", { 48, 55, 60, 64 } }, { "Glass Choir", { 48, 55, 60 } },   // v1.13.0
            { "Self-Oscillating Bell", { 72, 76, 79 } }, { "Feedback Growl", { 36 } }, { "Tuned Comb Pluck", { 60 } },   // v1.14.0
            { "Fold Scream", { 60 } }, { "Breathing Drone", { 48, 55, 60 } },
            { "Analog Kick", { 24 } }, { "Laser Zap", { 72 } }, { "Dub Chord", { 60, 64, 67 } },              // v1.15.0
            { "Chorused Strings", { 48, 55, 60, 64 } }, { "Pitch-Drop Tom", { 43 } },
            // v1.15.1: the reverb's presets, played as their descriptions say (chords, a single note, a held note)
            { "Hall Pad", { 48, 55, 60, 64 } }, { "Damped Room Keys", { 60 } }, { "Swell Echo Wash", { 48 } },
            // v1.16.1: the velocity presets (Accent Fold Bass is a sequence, played with no notes)
            { "Touch FM Keys", { 48, 60, 72 } },
            // v1.16.2: one key each for the CHORD presets (the chord is theirs), a chord for the aftertouch pad
            { "Pressure Swell", { 48, 55, 60 } }, { "Minor Seventh Stabs", { 57 } }, { "Dorian Organ Chords", { 50 } },
            // v1.16.5 "Movement": chords for the clouds, a low drone for the feedback (the two sequences play alone)
            { "Frozen Choir", { 48, 55, 60 } }, { "Tempo Cloud", { 48, 55, 60 } }, { "Breathing Feedback", { 36, 43 } },
            // v1.17.0: one key each for the CHORD presets (Harmonic Minor Pulse is a sequence, played with no notes)
            { "One-Finger Strings", { 48 } }, { "Rave Minor Stab", { 57 } }, { "Major Key Progression", { 53 } },
            { "Pressure Chord Swell", { 52 } }, { "Grain Chord Cloud", { 48 } },
            // v1.17.0: the LFO shapes and the PITCH envelope: held keys and chords, short high notes for the chirp
            { "Square Octave Flip", { 60 } }, { "Square Trance Gate", { 48, 55, 60, 64 } }, { "Saw Ramp Wah", { 48, 55, 60 } },
            { "Backwards Swell", { 48, 55, 60, 64 } }, { "Sample-and-Hold Burble", { 36 } }, { "Computer Bleeps", { 72 } },
            { "Saw Siren", { 60 } }, { "Random Drift Pad", { 48, 55, 60, 64 } }, { "Four-Bar Tide", { 48, 55, 60, 64 } },
            { "Rising Chirp", { 84 } }, { "Swoop-Up Lead", { 60 } }, { "Pitch-Click Pluck", { 60, 64, 67 } },
            // v1.17.0: the sequencer presets play alone, but Transpose waits for a key (C4: the pattern as written)
            { "Locrian Clock", { 60 } }, { "Latched Transpose", { 60 } },
            // v1.17.0: the sample, CHARACTER, echo and chord presets (one key each for the chords)
            { "Pad One-Shot", { 48, 55, 60 } }, { "Pad Release Tail", { 48, 55, 60 } }, { "Notch Sweep", { 48, 55, 60 } },
            { "Tape Slap Keys", { 60, 64, 67 } }, { "Klang Brass", { 55, 60 } }, { "Sub Octave Saturator", { 36 } },
            { "Bitecrushed Lead", { 60 } }, { "Velocity Growl", { 36 } }, { "Major Triad Brass", { 60 } },
            { "Diminished Tension", { 57 } }, { "Augmented Dream", { 48 } }, { "Sus2 Pluck", { 62 } },
            { "Dominant Seventh Keys", { 55 } }, { "Half-Diminished Pad", { 50 } }, { "Silent Film Dim7", { 57 } },
            // v1.17.3: the HEARD trace's presets, a low held key for the sweep, a chord for the ring
            { "Resonant Saw Sweep", { 36 } }, { "Ring Beat Organ", { 48, 55, 60 } },
            // v1.18.0: the code panel's presets, a low held key for the cutoff, a middle one for the fold
            { "Code: Cutoff by Hand", { 36 } }, { "Code: Fold by Hand", { 60 } },
            // The Bass and Percussion gaps (Acid, Snare, Open Hat and Clap are sequences, played with no notes)
            { "Drive Sub", { 36 } }, { "Reese", { 36, 43 } }, { "Wub", { 36 } }, { "Pluck Bass", { 36, 48 } },
            { "Crush Bass", { 36 } }, { "808 Kick", { 24 } }, { "Cowbell", { 72 } },
            // v1.18.2: hand-played scale-only chords (one key in the scale each) and the Lead gap; the rest are sequences
            { "Mixolydian Sus2", { 50, 57 } }, { "Whole Tone Aug", { 60, 66 } },
            { "Pulse Chorus", { 60 } }, { "Touch FM Lead", { 60 } }, { "Fold Touch", { 60 } }, { "Glide Singer", { 60, 64 } },
            // v1.18.2: the limits presets, one key each for the CHORD ones (the four sequences play alone)
            { "Event Horizon", { 48 } }, { "Tuned Cloud Cathedral", { 48 } }, { "Chaos Fold Lead", { 60 } }, { "Clangor Choir", { 48 } },
            { "Comb Nebula", { 48 } }, { "Tectonic Sub", { 36 } }, { "Pressure Beast", { 60 } }, { "Total Signal Path", { 48 } },
            // v1.18.2: the SLOW studies and A/B twins (a held note each); the two Record Loops play alone
            { "Slow Staircase", { 48 } }, { "Slow Fold Bloom", { 48 } }, { "Slow Ringing Stack", { 36 } },
            { "Twin Drive Bass", { 36 } }, { "Twin Character Keys", { 60 } }, { "Twin Chorus Pad", { 48, 55, 60 } },
            // v1.18.3: the arpeggiator presets, held keys as each description says (one key for the CHORD ones)
            { "Broken Chord Pad", { 48, 52, 55 } }, { "One-Finger Min7 Arp", { 45 } }, { "Sliding Acid Arp", { 36, 43, 39 } },
            { "Random Bell Arp", { 60, 64, 67 } }, { "Falling Glass Arp", { 48, 52, 55 } }, { "Rolling Octave Bass", { 40 } },
            { "Four-Octave Climber", { 36 } }, { "Fold Ladder", { 60, 64, 67 } }, { "Tuned Tick Arp", { 48, 52, 55 } },
            { "Arp Cathedral", { 48 } }, { "Grain Arp Storm", { 48, 52, 55 } }, { "Arp Feedback Engine", { 36, 43, 39 } },
            { "Beater Kick", { 36 } }, { "Tuned Snare", { 48 } },   // the two drums, played from the keys
            { "Marching Ridges", { 36 } },   // v1.18.4: one low key for the visualizer's ridges (Mountain Range plays alone)
        };
        const auto found = notes.find (name);
        return found != notes.end() ? found->second : std::vector<int> {};
    }

    struct RenderResult
    {
        bool finite = true;
        float peak = 0.0f, tail = 0.0f;
        double seconds = 0.0;
    };

    /**
        Plays a preset as its description says: held notes for `holdSeconds` (or the sequencer on its
        own clock, with no notes), then the notes released (or the sequencer stopped), then up to
        `tailSeconds` more. The tail is the loudest sample of the last 100 ms.
    */
    RenderResult renderPreset (NeonSynthProcessor& p, const std::vector<int>& notes, bool sequenced,
                               double holdSeconds, double tailSeconds)
    {
        RenderResult result;
        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi;
        // The notes start after 50 ms, once the output gain has settled at the preset's level
        // (it glides over 20 ms from the previous sound's).
        const int firstBlock = (int) (0.05 * testRate / blockSize) + 1;
        const int holdBlocks = firstBlock + (int) (holdSeconds * testRate / blockSize);
        const int totalBlocks = holdBlocks + (int) (tailSeconds * testRate / blockSize);
        const int tailBlocks = (int) (0.1 * testRate / blockSize) + 1;

        for (int b = 0; b < totalBlocks; ++b)
        {
            midi.clear();
            if (b == firstBlock)
                for (int i = 0; i < (int) notes.size(); ++i)
                    midi.addEvent (juce::MidiMessage::noteOn (1, notes[(size_t) i], (juce::uint8) 110), i * 40);
            if (b == holdBlocks)
            {
                for (int note : notes)
                    midi.addEvent (juce::MidiMessage::noteOff (1, note), 0);
                if (sequenced)
                    setParameter (p, "seqOn", 0.0f);
            }
            p.processBlock (buffer, midi);

            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < blockSize; ++i)
                {
                    const float v = buffer.getSample (ch, i);
                    result.finite = result.finite && std::isfinite (v);
                    result.peak = juce::jmax (result.peak, std::abs (v));
                    if (b >= totalBlocks - tailBlocks)
                        result.tail = juce::jmax (result.tail, std::abs (v));
                }
        }
        result.seconds = (double) totalBlocks * blockSize / testRate;
        return result;
    }

    void testFactoryPresetsLoadAndRender()
    {
        std::printf ("Every factory preset loads and renders\n");
        NeonSynthProcessor p;
        p.setRateAndBufferSizeDetails (testRate, blockSize);
        p.prepareToPlay (testRate, blockSize);
        auto& presets = p.getPresetManager();

        // Start from a sound far from every preset, so a parameter a preset forgot shows up.
        juce::String error;
        for (auto* parameter : p.getParameters())
            parameter->setValueNotifyingHost (0.77f);

        bool valuesRight = true, allFinite = true, allUnderClipper = true, allSilent = true, programsRight = true, padLoaded = true,
             spectrumRight = true;
        std::printf ("        %-16s %-11s %9s %12s\n", "preset", "category", "peak dBFS", "tail dBFS");
        for (int index = 0; index < PresetManager::numFactoryPresets; ++index)
        {
            const auto& preset = FactoryPresets::all()[(size_t) index];
            p.reset();
            setParameter (p, "seqScale", 0.0f);   // v1.17.0: with a scale set, a preset without one would keep it (testScaleKept)
            const bool loaded = presets.loadFactory (index);
            programsRight = programsRight && loaded && p.getCurrentProgram() == index && presets.getCurrentName() == preset.name
                         && presets.getCurrentCategory() == preset.category;

            for (auto* parameter : p.getParameters())
            {
                auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter);
                if (ranged == nullptr)
                    continue;
                float expected = ranged->convertFrom0to1 (ranged->getDefaultValue());
                for (const auto& [id, v] : preset.values)
                    if (ranged->getParameterID() == id)
                        expected = ranged->convertFrom0to1 (ranged->convertTo0to1 (v));   // as the range snaps it
                const float actual = ranged->convertFrom0to1 (ranged->getValue());
                if (std::abs (actual - expected) > 1.0e-4f * juce::jmax (1.0f, std::abs (expected)))
                {
                    valuesRight = false;
                    std::printf ("        %s: %s is %g, expected %g\n", preset.name, ranged->getParameterID().toRawUTF8(), actual, expected);
                }
            }
            // v1.12.0: the preset's harmonics, sanitised as any spectrum is; without any, the SAW set.
            auto expectedSpectrum = preset.harmonics != nullptr ? *PresetManager::parseHarmonics (preset.harmonics)
                                                                : HarmonicSpectrum::defaultSpectrum();
            expectedSpectrum.sanitise();
            if (p.getHarmonicSpectrum() != expectedSpectrum)
            {
                spectrumRight = false;
                std::printf ("        %s: the wrong harmonics after loading\n", preset.name);
            }
            padLoaded = padLoaded && p.withCurrentSample ([] (const SampleData* s) { return s != nullptr && s->getOrigin().isDefault; });
            if (preset.pattern != nullptr)
            {
                const auto steps = PresetManager::parsePattern (preset.pattern);
                for (int i = 0; i < StepSequencer::numSteps; ++i)
                {
                    const auto s = p.getSequencerStep (i);
                    const auto& e = steps[(size_t) i];
                    valuesRight = valuesRight && s.on == e.on && s.note == e.note && s.velocity == e.velocity
                               && s.tie == e.tie && s.slide == e.slide;
                }
            }

            const bool sequenced = plainValue (p, "seqOn") > 0.5f;
            const double attack = plainValue (p, "attack"), release = plainValue (p, "release");
            const auto result = renderPreset (p, notesFor (preset.name), sequenced,   // sequenced: none, but Transpose's key
                                              sequenced ? 4.0 : juce::jmax (2.0, attack + 2.0),
                                              juce::jmax (release + 4.0, p.getTailLengthSeconds()));   // v1.15.0: an echo's repeats
            const auto db = [] (float v) { return v > 0.0f ? juce::Decibels::gainToDecibels (v) : -200.0f; };
            std::printf ("        %-16s %-11s %9.1f %12.1f\n", preset.name, preset.category, db (result.peak), db (result.tail));

            allFinite = allFinite && result.finite;
            allUnderClipper = allUnderClipper && result.peak > 0.0f && result.peak < NeonSynthProcessor::softClipKnee;
            allSilent = allSilent && result.tail < 1.0e-5f;
            if (! (result.peak > 0.001f))
            {
                allUnderClipper = false;
                std::printf ("        %s is (almost) silent\n", preset.name);
            }
        }
        check (programsRight, "each loads as the current program, with its name and category");
        check (valuesRight, "each sets every parameter to its value or its default, and its pattern");
        check (padLoaded, "each plays the built-in pad");
        check (spectrumRight, "each loads its harmonics, or the SAW set when it has none (so a CUSTOM preset leaves nothing behind)");
        check (allFinite, "each renders finite audio");
        check (allUnderClipper, "each sounds, and peaks under the output soft clipper (-6 dBFS)");
        check (allSilent, "each ends in silence once released (sequenced ones: once the sequencer stops)");

        // v1.18.3: an ARP preset plays only from held keys, so each must sound from one key and from a triad.
        // The loop above has rendered one of the two (notesFor()), so only the other is rendered here.
        bool arpSounds = true;
        int arpPresets = 0;
        for (int index = 0; index < PresetManager::numFactoryPresets; ++index)
        {
            const auto& preset = FactoryPresets::all()[(size_t) index];
            p.reset();
            if (! presets.loadFactory (index) || plainValue (p, "arp") < 0.5f)
                continue;
            ++arpPresets;
            const auto keys = notesFor (preset.name).size() == 1 ? std::vector<int> { 48, 52, 55 } : std::vector<int> { 48 };
            p.reset();
            const auto result = renderPreset (p, keys, false, 3.0, juce::jmax (plainValue (p, "release") + 4.0, p.getTailLengthSeconds()));
            if (! (result.finite && result.peak > 0.01f && result.peak < NeonSynthProcessor::softClipKnee && result.tail < 1.0e-5f))
            {
                arpSounds = false;
                std::printf ("        %s with %d keys: peak %g, tail %g\n", preset.name, (int) keys.size(), result.peak, result.tail);
            }
        }
        check (arpPresets >= 12 && arpSounds, "each ARP preset sounds from one key and from a triad, under the clipper, and ends in silence");

        // A preset is the whole session: what was loaded before it leaves nothing behind.
        presets.loadFactory (13);
        presets.loadFactory (2);
        const auto afterWind = sessionText (p);
        presets.loadFactory (10);
        setParameter (p, "cutoff", 50.0f);
        p.setChopStep (5, true);
        presets.loadFactory (2);
        check (sessionText (p) == afterWind, "a preset loads the same session whatever came before it");
    }

    //==========================================================================
    void testSaveAndLoad (const juce::File& dir)
    {
        std::printf ("Save and load\n");
        NeonSynthProcessor p;
        p.setRateAndBufferSizeDetails (testRate, blockSize);
        p.prepareToPlay (testRate, blockSize);
        auto& presets = p.getPresetManager();
        presets.setUserFolder (dir.getChildFile ("not yet/Presets"));

        // A session far from the defaults: parameters, a pattern with a tie and a slide, CHOP, a sample.
        setParameter (p, "cutoff", 456.0f);
        setParameter (p, "source", 2.0f);
        setParameter (p, "seqLength", 7.0f);
        setParameter (p, "glide", 120.0f);
        p.setSequencerStep (3, { true, 41, 99, true, false });
        p.setSequencerStep (4, { true, 43, 77, false, true });
        p.setChopStep (0, true);
        const auto wav = dir.getChildFile ("tone.wav");
        writeWav (wav);
        juce::String error;
        check (p.loadSampleFile (wav, error), "the test sample loads");
        p.getAPVTS().state.setProperty ("view", 0, nullptr);
        const auto before = sessionText (p);

        check (! presets.getUserFolder().exists(), "the user folder does not exist before the first save");
        const auto file = presets.userFileFor ("Deep: Bass/1?");
        const bool saved = presets.saveFile (file, "Bass", error);
        check (saved && file.existsAsFile() && file.getParentDirectory() == presets.getUserFolder(),
               "SAVE creates the user folder and writes the file there (" + file.getFileName() + ")");
        check (file.getFileName().endsWith (".neonpreset") && ! file.getFileNameWithoutExtension().containsAnyOf ("/:?"),
               "the file name is made safe for every file system");
        check (presets.getCurrentName() == file.getFileNameWithoutExtension() && presets.getCurrentCategory() == "Bass"
                   && presets.getCurrentProgramIndex() == -1 && p.getCurrentProgram() == 0,
               "the saved file is now the current preset (not a host program)");

        const auto xml = juce::XmlDocument::parse (file);
        check (xml != nullptr && xml->hasTagName ("Parameters") && xml->getStringAttribute ("category") == "Bass"
                   && xml->getStringAttribute ("preset") == file.getFileNameWithoutExtension() && ! xml->hasAttribute ("program")
                   && xml->getChildByName ("Pattern") != nullptr && xml->getChildByName ("Chop") != nullptr
                   && xml->getChildByName ("Sample") != nullptr && xml->getChildByName ("Sample")->getStringAttribute ("flac").isNotEmpty(),
               "the file is the session's XML with category and preset (pattern, CHOP, the embedded sample)");

        // Something else, then the file again: the session comes back.
        presets.loadFactory (5);
        check (sessionText (p) != before, "a factory preset changes the session");
        p.getAPVTS().state.setProperty ("view", 1, nullptr);
        wav.deleteFile();   // the embedded copy must be what comes back
        check (presets.loadFile (file, error), "the preset file loads");
        p.getAPVTS().state.setProperty ("view", 0, nullptr);   // (the view is compared separately below)
        check (sessionText (p) == before, "save then load gives back the same session: parameters, pattern, CHOP, sample");
        check (presets.getCurrentName() == file.getFileNameWithoutExtension() && presets.getCurrentCategory() == "Bass",
               "with the file's name and category");

        // The window's view is the listener's choice, not the preset's.
        p.getAPVTS().state.setProperty ("view", 1, nullptr);
        p.getAPVTS().state.setProperty ("scanlines", false, nullptr);
        presets.loadFile (file, error);
        const bool viewKept = (int) p.getAPVTS().state.getProperty ("view") == 1 && ! (bool) p.getAPVTS().state.getProperty ("scanlines", true);
        presets.loadFactory (0);
        check (viewKept && (int) p.getAPVTS().state.getProperty ("view") == 1 && ! (bool) p.getAPVTS().state.getProperty ("scanlines", true),
               "loading a user or a factory preset keeps the window's view settings (SPECTRUM, SCANLINES)");

        // Categories.
        const auto plain = presets.userFileFor ("Plain");
        presets.saveFile (plain, {}, error);
        const auto odd = presets.userFileFor ("Odd");
        presets.saveFile (odd, "Banana", error);
        const auto plainXml = juce::XmlDocument::parse (plain), oddXml = juce::XmlDocument::parse (odd);
        check (plainXml != nullptr && ! plainXml->hasAttribute ("category") && oddXml != nullptr && ! oddXml->hasAttribute ("category"),
               "no category, or one that is not ours, is saved as none");
        auto edited = juce::XmlDocument::parse (plain);
        edited->setAttribute ("category", "  pad ");
        edited->setAttribute ("program", 4);
        const auto hand = dir.getChildFile ("hand.neonpreset");
        edited->writeTo (hand);
        presets.loadFile (hand, error);
        check (presets.getCurrentCategory() == "Pad" && presets.getCurrentProgramIndex() == -1 && presets.getCurrentName() == "hand",
               "a hand-edited category is read leniently; a user file never claims to be a host program");

        // Previous and next: the factory bank, then the user's presets, sorted, wrapping around.
        const auto users = presets.getUserPresets();
        check (users.size() == 3 && users[1].getFileNameWithoutExtension() == "Odd" && users[2].getFileNameWithoutExtension() == "Plain",
               "the user folder lists its presets sorted by name");
        presets.loadFactory (PresetManager::numFactoryPresets - 1);
        presets.step (+1);
        const bool toFirstUser = presets.getCurrentFile() == users[0];
        presets.step (+1);
        const bool toSecondUser = presets.getCurrentFile() == users[1];
        presets.loadFile (users[2], error);
        presets.step (+1);
        const bool wrapsToFactory = presets.getCurrentProgramIndex() == 0;
        presets.step (-1);
        const bool backToLastUser = presets.getCurrentFile() == users[2];
        check (toFirstUser && toSecondUser && wrapsToFactory && backToLastUser,
               "next goes from the last factory preset to the user's, and wraps; previous goes back");

        users[1].replaceWithText ("<Parameters><Pattern");   // damaged
        presets.loadFile (users[0], error);
        presets.step (+1);
        check (presets.getCurrentFile() == users[2], "next skips a damaged user preset");

        // Broken files: refused, nothing changes.
        presets.loadFactory (7);
        const auto good = sessionText (p);
        bool refused = true;
        const auto junk = dir.getChildFile ("junk.neonpreset");
        for (const char* text : { "", "not xml", "<Other/>", "<Parameters stateVersion=\"4\"", "<Parameters stateVersion=\"4\"><PARAM id=\"cutoff\" value=\"30\"/>" })
        {
            junk.replaceWithText (text);
            refused = refused && ! presets.loadFile (junk, error) && error.isNotEmpty();
        }
        refused = refused && ! presets.loadFile (dir.getChildFile ("missing.neonpreset"), error);
        check (refused && sessionText (p) == good && presets.getCurrentProgramIndex() == 7,
               "a missing, empty, non-XML, cut-short or foreign file is refused, and the current sound stays");
    }

    //==========================================================================
    void testPrograms()
    {
        std::printf ("Host programs\n");
        NeonSynthProcessor p;
        p.setRateAndBufferSizeDetails (testRate, blockSize);
        p.prepareToPlay (testRate, blockSize);
        HostListener host;
        p.addListener (&host);

        bool namesRight = p.getNumPrograms() == PresetManager::numFactoryPresets;
        for (int i = 0; i < p.getNumPrograms(); ++i)
            namesRight = namesRight && p.getProgramName (i) == FactoryPresets::all()[(size_t) i].name;
        check (namesRight, "every program named after its factory preset");
        check (p.getCurrentProgram() == 0 && p.getPresetManager().getCurrentName().isEmpty(), "a new instance has no preset (program 0)");

        pumpMessages();
        host.programChanges = host.stateChanges = 0;
        p.setCurrentProgram (9);
        const bool loaded = p.getCurrentProgram() == 9 && std::abs (plainValue (p, "cutoff") - 700.0f) < 0.5f;
        const bool notYet = host.programChanges == 0;
        pumpMessages();
        check (loaded, "setCurrentProgram loads that factory preset");
        check (notYet && host.programChanges == 1 && host.stateChanges >= 1,
               "the host hears of it afterwards, on the message thread (program and state changed)");
        p.setCurrentProgram (-1);
        p.setCurrentProgram (PresetManager::numFactoryPresets);
        check (p.getCurrentProgram() == 9, "an out-of-range program number is ignored");

        // The session remembers the program, so a restored project reports the same one.
        setParameter (p, "cutoff", 1234.0f);
        const auto session = save (p);
        NeonSynthProcessor restored;
        restored.setStateInformation (session.getData(), (int) session.getSize());
        check (restored.getCurrentProgram() == 9 && restored.getPresetManager().getCurrentName() == "Rounded Bass"
                   && std::abs (plainValue (restored, "cutoff") - 1234.0f) < 0.5f,
               "a restored session reports the program it came from, with its own edits");

        // A session from before v1.11.0 has no preset.
        restored.setCurrentProgram (3);
        juce::MemoryBlock old;
        if (auto xml = juce::XmlDocument::parse (juce::File (NEONSYNTH_TESTS_DIR).getChildFile ("fixtures/state/v1.10.0.xml")))
            juce::AudioProcessor::copyXmlToBinary (*xml, old);
        restored.setStateInformation (old.getData(), (int) old.getSize());
        check (old.getSize() > 0 && restored.getCurrentProgram() == 0 && restored.getPresetManager().getCurrentName().isEmpty()
                   && restored.getPresetManager().getCurrentProgramIndex() == -1,
               "a v1.10.0 session loads with no preset");

        // Hostile values in a session's preset attributes.
        auto hostile = juce::AudioProcessor::getXmlFromBinary (session.getData(), (int) session.getSize());
        hostile->setAttribute ("program", 4000);
        hostile->setAttribute ("category", juce::String::repeatedString ("x", 5000));
        hostile->setAttribute ("preset", juce::String::repeatedString ("y", 100000));
        juce::MemoryBlock block;
        juce::AudioProcessor::copyXmlToBinary (*hostile, block);
        restored.setStateInformation (block.getData(), (int) block.getSize());
        check (restored.getPresetManager().getCurrentProgramIndex() == -1 && restored.getPresetManager().getCurrentCategory().isEmpty()
                   && restored.getPresetManager().getCurrentName().length() <= 128,
               "a session's preset attributes are checked: program in range, a known category, a short name");
        p.removeListener (&host);
    }

    //==========================================================================
    // v1.17.0: a preset with no scale of its own keeps the KEY and SCALE chosen in the window.
    int factoryIndex (const char* name)
    {
        for (int i = 0; i < PresetManager::numFactoryPresets; ++i)
            if (juce::String (FactoryPresets::all()[(size_t) i].name) == name)
                return i;
        return -1;
    }

    void testScaleKept (const juce::File& dir)
    {
        std::printf ("The scale lock across presets\n");
        NeonSynthProcessor p;
        p.setRateAndBufferSizeDetails (testRate, blockSize);
        p.prepareToPlay (testRate, blockSize);
        auto& presets = p.getPresetManager();
        presets.setUserFolder (dir.getChildFile ("scale/Presets"));
        const auto keyScale = [&p] { return std::make_pair (juce::roundToInt (plainValue (p, "seqKey")), juce::roundToInt (plainValue (p, "seqScale"))); };
        const auto patternOf = [] (const NeonSynthProcessor& q)
        {
            juce::String text;
            for (int i = 0; i < StepSequencer::numSteps; ++i)
            {
                const auto s = q.getSequencerStep (i);
                text << (s.on ? 1 : 0) << ":" << s.note << ":" << s.velocity << " ";
            }
            return text;
        };

        const int bells = factoryIndex ("Generative Bells"), dorian = factoryIndex ("Dorian Organ Chords"), plain = 0;
        check (bells >= 0 && dorian >= 0, "the presets used here exist");

        // D minor pentatonic chosen, then a preset without a scale: kept, and its pattern loads as written.
        setParameter (p, "seqKey", 2.0f);
        setParameter (p, "seqScale", 10.0f);
        NeonSynthProcessor fresh;
        fresh.getPresetManager().loadFactory (plain);
        presets.loadFactory (plain);
        check (keyScale() == std::make_pair (2, 10), "a preset without a scale keeps KEY D and SCALE Minor pentatonic");
        check (patternOf (p) == patternOf (fresh), "and its pattern loads as written (no step is moved into the scale)");

        // A preset with its own scale sets it; the next preset without one keeps that.
        presets.loadFactory (dorian);
        check (keyScale() == std::make_pair (2, 2), "Dorian Organ Chords sets its own KEY and SCALE (D Dorian)");
        setParameter (p, "seqKey", 7.0f);
        presets.loadFactory (bells);
        check (keyScale() == std::make_pair (0, 9), "Generative Bells sets C major pentatonic, its own");
        presets.loadFactory (plain);
        check (keyScale() == std::make_pair (0, 9), "the next preset without a scale keeps the last one");

        // With SCALE off there is no lock to keep: the preset's KEY and SCALE load, as before v1.17.0.
        setParameter (p, "seqScale", 0.0f);
        setParameter (p, "seqKey", 5.0f);
        presets.loadFactory (plain);
        check (keyScale() == std::make_pair (0, 0), "with SCALE off a preset loads exactly as saved");

        // A user preset is the same: its own scale loads, none keeps the user's.
        setParameter (p, "seqKey", 4.0f);
        setParameter (p, "seqScale", 1.0f);
        juce::String error;
        check (presets.saveFile (presets.userFileFor ("E Major"), "Keys", error), "a preset in E major saves");
        setParameter (p, "seqScale", 0.0f);
        check (presets.saveFile (presets.userFileFor ("No Scale"), "Keys", error), "a preset without a scale saves");
        setParameter (p, "seqKey", 5.0f);
        setParameter (p, "seqScale", 4.0f);
        presets.loadFile (presets.userFileFor ("E Major"), error);
        check (keyScale() == std::make_pair (4, 1), "a user preset with a scale sets its own");
        setParameter (p, "seqKey", 5.0f);
        setParameter (p, "seqScale", 4.0f);
        presets.loadFile (presets.userFileFor ("No Scale"), error);
        check (keyScale() == std::make_pair (5, 4), "a user preset without one keeps F Lydian");

        // v1.18.2: a preset with a fixed CHORD and no scale of its own plays as made: SCALE Off.
        if (const int strings = factoryIndex ("Minor Seventh Stabs"); strings >= 0)
        {
            setParameter (p, "seqKey", 5.0f);
            setParameter (p, "seqScale", 4.0f);
            presets.loadFactory (strings);
            check (keyScale().second == 0, "a fixed-CHORD preset without a scale loads with SCALE off, so no key is silent");
        }
        else check (false, "Minor Seventh Stabs exists");

        // A session restored by the host is not a preset: every parameter as saved.
        setParameter (p, "seqKey", 0.0f);
        setParameter (p, "seqScale", 0.0f);
        const auto session = save (p);
        setParameter (p, "seqKey", 9.0f);
        setParameter (p, "seqScale", 6.0f);
        p.setStateInformation (session.getData(), (int) session.getSize());
        check (keyScale() == std::make_pair (0, 0), "a restored session gets its own KEY and SCALE back exactly (C, off)");
    }
}

// v1.18.4: the preset files that carry a recording (demos/samples/grains/presets/, written by
// docs/demo/grain_presets.py) load as anyone would load them, and play under the soft clipper.
static void testGrainPresetFiles()
{
    std::printf ("The grain recordings' preset files\n");
    const auto folder = juce::File (NEONSYNTH_TESTS_DIR).getSiblingFile ("demos").getChildFile ("samples/grains/presets");
    const auto files = folder.findChildFiles (juce::File::findFiles, false, juce::String ("*") + PresetManager::fileExtension);
    check (files.size() == 7, "seven preset files in demos/samples/grains/presets");
    for (const auto& file : files)
    {
        NeonSynthProcessor p;
        p.setRateAndBufferSizeDetails (testRate, blockSize);
        p.prepareToPlay (testRate, blockSize);
        juce::String error;
        const bool loaded = p.getPresetManager().loadFile (file, error);
        const auto status = p.getSampleStatus();
        check (loaded && status.problem.isEmpty() && status.name.endsWith (".flac") && p.getPresetManager().getCurrentCategory().isNotEmpty(),
               (file.getFileNameWithoutExtension() + ": loads with its recording and category").toRawUTF8());
        const auto name = file.getFileNameWithoutExtension();
        const std::vector<int> keys = name.contains ("Choir") ? std::vector<int> { 48, 51, 55, 60 }
                                    : name.contains ("Drum")  ? std::vector<int> { 60, 64, 67 }
                                    : name.contains ("Talking") || name.contains ("Ladder") ? std::vector<int> { 48 } : std::vector<int> { 60 };
        const auto result = renderPreset (p, keys, false, 4.0, 5.0);
        std::printf ("        %-24s peak %6.1f dBFS\n", name.toRawUTF8(), juce::Decibels::gainToDecibels (result.peak));
        check (result.finite && result.peak > 0.01f && result.peak < NeonSynthProcessor::softClipKnee && result.tail < 1.0e-5f,
               (name + ": sounds, peaks under the soft clipper and ends in silence").toRawUTF8());
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;   // the change messages and the host notification use the message thread
    desktoptest::ignoreXErrorsLikeAJuceApplication();   // the preset bar's menu and windows (DesktopWindowSupport.h)
    const auto dir = juce::File::createTempFile ("neonsynth-presets");
    dir.createDirectory();

    testFactoryData();
    testFactoryPresetsLoadAndRender();
    testSaveAndLoad (dir);
    testGrainPresetFiles();
    testPrograms();
    testScaleKept (dir);
    testPresetBar (dir);
    testPresetBarFavourites (dir);
    testPresetBarWindows (dir);

    dir.deleteRecursively();
    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
