// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <utility>
#include <vector>

/**
    The factory bank (v1.11.0): 100 presets compiled into the plugin (PresetManager::numFactoryPresets), which are also the host's
    program list (NeonSynthProcessor::getProgramName and friends).

    Each preset is written as data, in each parameter's own units (Hz, seconds, %, a choice's
    index), so a value can be changed by ear without any tool: PresetManager turns an entry into
    a complete session (every parameter, the pattern, CHOP, the built-in pad) and loads it through
    setStateInformation like any other preset. A parameter not listed takes its default, so each
    preset sounds the same whatever was loaded before it.

    Sources: the factory preset ideas of the v1.10 roadmap and the user manual's sound-design
    recipes (rounded bass, slow pad, frozen and moving granular, random pluck, chopped lead, wind).
    Sample-based presets use the built-in pad, so the bank needs no files. GLIDE, LEGATO and SLIDE
    appear in two presets (Rounded Bass, Chopped Lead); every other v1.11 parameter stays at its
    default.

    Patterns are 16 space-separated steps: a note name with C4 = MIDI 60 ("D#3"), then
    ":velocity", a leading "-" for a step that is off (its note is kept, as in the grid), and a
    trailing "~" for a tie or "/" for a slide into the next step. nullptr = the default pattern.
    v1.16.5: "?chance" (0-100, the chance the step plays) after the velocity and before the tie
    or slide mark, as in "E4:90?60/"; absent = 100%.
*/
namespace FactoryPresets
{
    struct Preset
    {
        const char* name;
        const char* category;       ///< one of PresetManager's categories
        const char* description;    ///< one line: what it is and how to play it
        std::vector<std::pair<const char*, float>> values;   ///< parameter ID, value in the parameter's units
        const char* pattern = nullptr;   ///< nullptr: the default bassline
        const char* chop    = nullptr;   ///< CHOP's 16 steps, "1" = chopped; nullptr: every second step
        const char* harmonics = nullptr; ///< CUSTOM's harmonics, "k:level" or "k:level@phase"
                                         ///< (k 1..32, level 0..1, phase in radians), unlisted ones 0;
                                         ///< nullptr: the SAW set a new session starts with
        const char* chopDepths = nullptr; ///< CHOP's 16 depths, "0".."15" separated by spaces;
                                          ///< replaces `chop` when given
    };

    inline const std::vector<Preset>& all()
    {
        // Choice indices: waveform 0 Sine, 1 Square, 2 Triangle, 3 Sawtooth; source 0 Oscillator,
        // 1 Sample, 2 Granular, 3 Random; filterMode 0 Low-pass, 1 High-pass, 2 Band-pass, 3 Notch;
        // seqRate 0 1/8, 1 1/16; lfoShape 0 Sine, 1 Triangle, 2 Square, 3 Saw, 4 Random;
        // seqRate 2 1/32, 3 1/8T, 4 1/16T; seqMode 0 Layer, 1 Replace, 2 Transpose; seqScale 3 Phrygian, 4 Lydian,
        // 5 Mixolydian, 6 Natural minor, 7 Locrian, 11 Blues, 12 Whole tone; seqKey 4 E, 5 F, 7 G, 11 B;
        // smpLoop 0 One-shot, 2 Loop until release; filterMode 3 Notch; characterType 1 Tape Slap, 3 Metallic Klang,
        // 4 Sub Octave, 5 Bitecrusher; echoDivision 0 1/2, 1 1/4., 2 1/4, 3 1/4T, 6 1/8T, 7 1/16.; chord 2 Major,
        // 4 Dim, 5 Aug, 6 Sus2, 8 7, 11 Min7b5, 12 Dim7;
        // lfoDivision 0 4 bars, 1 2 bars, 2 1 bar, 3 1/2, 4 1/4, 5 1/8, 6 1/16, 7 1/8T, 8 1/16T;
        // smpLoop 1 Loop; seqKey 9 A; seqScale 10 Minor pentatonic.
        static const std::vector<Preset> presets
        {
            // ── Keys ──────────────────────────────────────────────────────────
            { "Glass Bell", "Keys", "A folded sine that rings and mellows as it fades; play from C6 up",
              { { "waveform", 0.0f }, { "foldMix", 100.0f }, { "foldDrive", 5.0f },
                { "attack", 0.001f }, { "decay", 2.0f }, { "sustain", 0.0f }, { "release", 1.5f },
                { "cutoff", 3000.0f }, { "filterEnvAmt", 1.6f }, { "filterAttack", 0.001f },
                { "filterDecay", 1.8f }, { "filterSustain", 0.0f }, { "filterRelease", 1.5f },
                { "gain", -9.0f } } },

            { "Comb Chime", "Keys", "A combed, lightly folded triangle: a metallic chime with a soft ring",
              { { "waveform", 2.0f }, { "chopOvertone", 100.0f }, { "chopComb", 3.0f },
                { "foldMix", 40.0f }, { "foldDrive", 2.0f },
                { "attack", 0.002f }, { "decay", 1.4f }, { "sustain", 0.0f }, { "release", 0.8f },
                { "cutoff", 7000.0f }, { "gain", -5.0f } } },

            { "Marimba Chop", "Keys", "A chopped square with a short decay: wooden, hollow mallet notes",
              { { "waveform", 1.0f }, { "chopOvertone", 100.0f }, { "chopComb", 4.0f },
                { "attack", 0.001f }, { "decay", 0.45f }, { "sustain", 0.0f }, { "release", 0.3f },
                { "cutoff", 3500.0f }, { "gain", -7.0f } } },

            // ── Bass ──────────────────────────────────────────────────────────
            { "Warm Sub", "Bass", "A sine with a touch of fold, centred: a round sub bass for C1 to C3",
              { { "waveform", 0.0f }, { "foldMix", 25.0f }, { "foldDrive", 2.0f },
                { "attack", 0.005f }, { "decay", 0.3f }, { "sustain", 0.8f }, { "release", 0.2f },
                { "cutoff", 900.0f }, { "width", 0.0f } } },

            { "Folded Growl", "Bass", "A hard-folded sawtooth under a low-pass: a gritty, growling bass",
              { { "waveform", 3.0f }, { "foldMix", 100.0f }, { "foldDrive", 8.0f },
                { "attack", 0.003f }, { "decay", 0.4f }, { "sustain", 0.7f }, { "release", 0.15f },
                { "cutoff", 1500.0f }, { "width", 0.1f }, { "gain", -2.0f } } },

            // ── Lead ──────────────────────────────────────────────────────────
            { "Chopped Lead", "Lead", "A chopped, folded sawtooth, mono: overlapping keys glide (legato)",
              { { "waveform", 3.0f }, { "chopOvertone", 100.0f }, { "chopComb", 2.0f },
                { "noiseLevel", 5.0f }, { "foldDrive", 3.0f }, { "foldMix", 50.0f },
                { "attack", 0.005f }, { "decay", 0.3f }, { "sustain", 0.6f }, { "release", 0.2f },
                { "cutoff", 6000.0f }, { "width", 0.3f },
                { "voiceCount", 1.0f }, { "legato", 1.0f }, { "glide", 80.0f } } },

            // ── Pad ───────────────────────────────────────────────────────────
            { "Sampled Pad", "Pad", "The built-in pad looped through its middle half; hold chords",
              { { "source", 1.0f }, { "smpRoot", 60.0f }, { "smpLoop", 1.0f }, { "smpStart", 0.0f },
                { "smpLoopStart", 0.25f }, { "smpLoopEnd", 0.75f }, { "smpXfade", 20.0f },
                { "attack", 0.8f }, { "decay", 0.6f }, { "sustain", 0.75f }, { "release", 2.0f },
                { "cutoff", 3000.0f }, { "width", 0.7f }, { "gain", -4.0f } } },

            { "Shimmer Cloud", "Pad", "Dense, short grains of the pad, slowly scanned; play octaves or fifths",
              { { "source", 2.0f }, { "grPos", 0.4f }, { "grScan", 0.1f }, { "grSize", 40.0f },
                { "grDensity", 90.0f }, { "grSpray", 0.35f }, { "grJitter", 20.0f },
                { "attack", 0.8f }, { "sustain", 0.7f }, { "release", 2.5f }, { "cutoff", 9000.0f } } },

            { "Frozen Cloud", "Pad", "Long grains held at one point of the pad; move POS to explore",
              { { "source", 2.0f }, { "grPos", 0.5f }, { "grScan", 0.0f }, { "grSize", 150.0f },
                { "grDensity", 35.0f }, { "grSpray", 0.1f }, { "grJitter", 5.0f },
                { "attack", 0.5f }, { "decay", 0.3f }, { "sustain", 0.8f }, { "release", 2.0f },
                { "cutoff", 4000.0f }, { "gain", 4.0f } } },

            // ── Sequence ──────────────────────────────────────────────────────
            { "Rounded Bass", "Sequence", "The default bassline on a filtered sawtooth, with two slides",
              { { "waveform", 3.0f }, { "attack", 0.005f }, { "decay", 0.18f }, { "sustain", 0.35f },
                { "release", 0.1f }, { "cutoff", 700.0f }, { "width", 0.0f },
                { "seqOn", 1.0f }, { "seqRate", 1.0f }, { "seqGate", 0.4f }, { "glide", 60.0f } },
              "C3:112 -C3:90 C4:80 C3:100 D#3:112 -D#3:90 G3:90 A#3:80/ "
              "C3:112 -C3:90 C4:80 C3:100/ F3:112 -F3:90 G3:90 D#3:80" },

            { "Random Pluck", "Sequence", "Random-source plucks in 1/8 with velocity accents; each note differs",
              { { "source", 3.0f }, { "attack", 0.003f }, { "decay", 0.25f }, { "sustain", 0.0f },
                { "release", 0.12f }, { "cutoff", 2500.0f },
                { "seqOn", 1.0f }, { "seqRate", 0.0f }, { "seqGate", 0.35f } },
              "C4:120 -C4:80 G3:70 C4:90 D#4:110 -D#4:80 C4:70 G3:90 "
              "A#3:120 -A#3:80 C4:70 D#4:90 F4:110 D#4:70 C4:90 G3:70" },

            { "Broken Radio", "Sequence", "A noisy, folded Random wave in A minor pentatonic, 12 steps against the bar",
              { { "source", 3.0f }, { "noiseLevel", 15.0f }, { "foldMix", 30.0f }, { "foldDrive", 4.0f },
                { "attack", 0.002f }, { "decay", 0.15f }, { "sustain", 0.2f }, { "release", 0.1f },
                { "cutoff", 3000.0f },
                { "seqOn", 1.0f }, { "seqRate", 1.0f }, { "seqGate", 0.4f },
                { "seqLength", 12.0f }, { "seqKey", 9.0f }, { "seqScale", 10.0f } },
              "A3:110 -A3:80 C4:90 E4:100 D4:80 -D4:80 G3:100 A3:90 "
              "C4:110 -C4:80 E3:90 G3:80 A4:100 G4:80 E4:90 D4:70" },

            // ── Percussion ────────────────────────────────────────────────────
            { "Closed Hat Loop", "Percussion", "High-passed noise ticks in 1/16 with accents on the beat",
              { { "noiseLevel", 100.0f }, { "attack", 0.001f }, { "decay", 0.05f }, { "sustain", 0.0f },
                { "release", 0.05f }, { "filterMode", 1.0f }, { "cutoff", 7000.0f }, { "width", 0.0f },
                { "seqOn", 1.0f }, { "seqRate", 1.0f }, { "seqGate", 0.3f } },
              "C4:120 C4:60 C4:90 C4:60 C4:120 C4:60 C4:90 C4:75 "
              "C4:120 C4:60 C4:90 C4:60 C4:120 C4:70 C4:100 C4:80" },

            // ── FX ────────────────────────────────────────────────────────────
            { "Wind Sweep", "FX", "Band-passed noise that rises into a whistle and gusts; hold low notes",
              { { "noiseLevel", 100.0f }, { "filterMode", 2.0f }, { "cutoff", 600.0f }, { "filterRes", 55.0f },
                { "attack", 2.5f }, { "sustain", 1.0f }, { "release", 3.0f },
                { "filterEnvAmt", 2.0f }, { "filterAttack", 3.0f }, { "filterDecay", 4.0f },
                { "filterSustain", 0.3f }, { "filterRelease", 3.0f }, { "filterVel", 1.0f },
                { "lfoShape", 4.0f }, { "lfoRate", 0.2f }, { "lfoCutoff", 1.0f }, { "width", 0.8f },
                { "gain", -3.0f } } },

            { "Gale", "FX", "Wind Sweep louder and wilder: a howling, gritty storm; add a fifth above",
              { { "noiseLevel", 100.0f }, { "filterMode", 2.0f }, { "cutoff", 900.0f }, { "filterRes", 80.0f },
                { "filterDrive", 30.0f },
                { "attack", 2.5f }, { "sustain", 1.0f }, { "release", 3.0f },
                { "filterEnvAmt", 3.0f }, { "filterAttack", 3.0f }, { "filterDecay", 2.0f },
                { "filterSustain", 0.3f }, { "filterRelease", 3.0f }, { "filterVel", 1.0f },
                { "lfoShape", 1.0f }, { "lfoRate", 0.35f }, { "lfoCutoff", 1.5f }, { "lfoAmp", 30.0f },
                { "width", 0.8f }, { "gain", -9.0f } } },

            { "Drifting Cloud", "FX", "Grains scanning forward through the pad: a moving atmosphere",
              { { "source", 2.0f }, { "grPos", 0.2f }, { "grScan", 0.2f }, { "grSize", 100.0f },
                { "grDensity", 45.0f }, { "grSpray", 0.25f }, { "grJitter", 12.0f },
                { "attack", 0.3f }, { "decay", 0.5f }, { "sustain", 0.7f }, { "release", 1.5f },
                { "width", 0.6f } } },

            // ── v1.12.0 "Fourier": CUSTOM harmonics and NAIVE ─────────────────
            // Appended, so the host's programs 1-16 keep their numbers.
            { "Drawbar Organ", "Keys", "CUSTOM: harmonics 1, 2, 3, 4, 6 and 8, like an organ's drawbars; add the mod wheel for vibrato",
              { { "custom", 1.0f }, { "attack", 0.002f }, { "decay", 0.1f }, { "sustain", 1.0f }, { "release", 0.08f },
                { "cutoff", 12000.0f }, { "width", 0.4f }, { "gain", -16.0f } },
              nullptr, nullptr, "1:1 2:0.8 3:0.6 4:0.5 6:0.3 8:0.25" },

            { "Square Ladder", "Keys", "CUSTOM: harmonics 1, 4, 9, 16 and 25 only, a bell that is still in tune; play from C4 up",
              { { "custom", 1.0f }, { "attack", 0.001f }, { "decay", 2.5f }, { "sustain", 0.0f }, { "release", 1.5f },
                { "cutoff", 14000.0f }, { "gain", -12.0f } },
              nullptr, nullptr, "1:1 4:0.5 9:0.35 16:0.25 25:0.18" },

            { "Octave Stack", "Bass", "CUSTOM: harmonics 1, 2, 4 and 8, octaves with no fifths; mono",
              { { "custom", 1.0f }, { "attack", 0.004f }, { "decay", 0.35f }, { "sustain", 0.6f }, { "release", 0.15f },
                { "cutoff", 2500.0f }, { "width", 0.0f }, { "voiceCount", 1.0f }, { "gain", -4.0f } },
              nullptr, nullptr, "1:1 2:0.6 4:0.35 8:0.2" },

            { "Hollow Reed", "Lead", "CUSTOM: odd harmonics only, the hollow tone of a clarinet; slow vibrato",
              { { "custom", 1.0f }, { "attack", 0.03f }, { "decay", 0.2f }, { "sustain", 0.85f }, { "release", 0.25f },
                { "cutoff", 4000.0f }, { "lfoRate", 5.0f }, { "lfoPitch", 0.12f }, { "width", 0.2f }, { "gain", -2.5f } },
              nullptr, nullptr, "1:1 3:0.45 5:0.25 7:0.15 9:0.1 11:0.07" },

            { "Phase Matters", "Lead", "A sawtooth's levels with scattered phases, folded: press ZERO PHASE and the tone changes, though without FOLD it would not",
              { { "custom", 1.0f }, { "harmonics", 16.0f }, { "foldMix", 80.0f }, { "foldDrive", 3.0f },
                { "attack", 0.005f }, { "decay", 0.3f }, { "sustain", 0.7f }, { "release", 0.2f },
                { "cutoff", 7000.0f }, { "width", 0.3f }, { "gain", -4.0f } },
              nullptr, nullptr,
              "1:0.5@0.4 2:0.25@2.9 3:0.1667@5.1 4:0.125@1.3 5:0.1@4.4 6:0.0833@0.9 7:0.0714@3.6 8:0.0625@5.8 "
              "9:0.0556@2.2 10:0.05@4.9 11:0.0455@0.2 12:0.0417@3.1 13:0.0385@5.5 14:0.0357@1.7 15:0.0333@4.0 16:0.03125@6.1" },

            { "Aliased Arcade", "Lead", "NAIVE: a square with no band-limiting, so high notes alias into chiptune grit; play from C6 up",
              { { "waveform", 1.0f }, { "naive", 1.0f }, { "filterEnabled", 0.0f },
                { "attack", 0.001f }, { "decay", 0.2f }, { "sustain", 0.5f }, { "release", 0.1f },
                { "width", 0.2f }, { "gain", -8.0f } } },

            { "Vowel Ah", "Pad", "CUSTOM: a hump at harmonics 6 to 9 over a soft slope, like a sung vowel; best around C3",
              { { "custom", 1.0f }, { "attack", 0.6f }, { "decay", 0.5f }, { "sustain", 0.8f }, { "release", 2.0f },
                { "cutoff", 6000.0f }, { "width", 0.7f }, { "gain", -9.5f } },
              nullptr, nullptr, "1:0.6 2:0.35 3:0.25 4:0.2 5:0.3 6:0.5 7:0.6 8:0.5 9:0.35 10:0.2 11:0.1 12:0.08" },

            { "Fold-back Siren", "FX", "NAIVE: a slowly rising and falling sawtooth whose aliases move the other way; hold a note from C6 up",
              { { "waveform", 3.0f }, { "naive", 1.0f }, { "filterEnabled", 0.0f },
                { "attack", 0.5f }, { "sustain", 1.0f }, { "release", 1.5f },
                { "lfoShape", 1.0f }, { "lfoRate", 0.1f }, { "lfoPitch", 12.0f }, { "width", 0.5f }, { "gain", -1.0f } } },

            // ── v1.13.0 ───────────────────────────────────────────────────────
            // A tubular bell's strike note is heard from partials near 2:3:4 above a weak hum,
            // with fainter high partials, a bright strike that mellows and a long ring. CUSTOM
            // builds that from whole harmonics; a slow, shallow tremolo gives the beating of a
            // real tube. (The ring modulator later in v1.13 can add true inharmonicity.)
            { "Tubular Bells", "Keys", "CUSTOM: strike partials 2, 3 and 4 over a weak hum, a bright strike and a long ring; play from C4 to C6",
              { { "custom", 1.0f }, { "harmonics", 17.0f },
                { "attack", 0.001f }, { "decay", 5.0f }, { "sustain", 0.0f }, { "release", 4.0f },
                { "cutoff", 2500.0f }, { "filterEnvAmt", 2.0f }, { "filterAttack", 0.001f }, { "filterDecay", 1.5f }, { "filterSustain", 0.0f },
                { "filterRelease", 2.0f }, { "lfoRate", 3.5f }, { "lfoAmp", 8.0f }, { "width", 0.5f }, { "gain", -8.0f },
                { "ringRatio", 2.76f }, { "ringMix", 12.0f },     // a touch of ring at a bell's inharmonic ratio
                // v1.15.0 (Julian, 28 Nov 2026): a dotted-1/8 ping-pong echo, low in the mix, darker each repeat.
                { "echoSync", 1.0f }, { "echoDivision", 4.0f }, { "echoFeedback", 35.0f }, { "echoTone", 4000.0f },
                { "echoPingPong", 1.0f }, { "echoMix", 18.0f } },
              nullptr, nullptr, "1:0.15 2:0.9 3:0.8 4:0.7 5:0.2 6:0.35 8:0.2 9:0.25 11:0.12 13:0.15 17:0.08" },

            { "Acid Line", "Sequence", "A 303-style line: resonant sawtooth, snappy filter envelope, accents open the filter, SLIDE steps glide",
              { { "waveform", 3.0f }, { "attack", 0.003f }, { "decay", 0.3f }, { "sustain", 0.6f }, { "release", 0.04f },
                { "cutoff", 350.0f }, { "filterRes", 82.0f }, { "filterDrive", 30.0f },
                { "filterEnvAmt", 3.2f }, { "filterAttack", 0.001f }, { "filterDecay", 0.22f }, { "filterSustain", 0.0f },
                { "filterRelease", 0.08f }, { "filterVel", 1.5f }, { "width", 0.0f }, { "gain", -8.0f },
                { "seqOn", 1.0f }, { "seqRate", 1.0f }, { "seqGate", 0.5f }, { "glide", 60.0f } },
              "A2:120 A2:70 A3:100/ A2:70 -A2:70 C3:120 A2:70 G3:110/ "
              "A2:70 D#3:100 A2:70 -A2:70 C3:120/ D3:80 A2:70 G2:110" },

            { "Orchestra Hit", "Keys", "CUSTOM: a bright brass-and-strings stab with a noisy bite, after the 1980s sampled orchestra hit; play short chords",
              { { "custom", 1.0f }, { "harmonics", 24.0f }, { "noiseLevel", 8.0f },
                { "attack", 0.002f }, { "decay", 0.45f }, { "sustain", 0.0f }, { "release", 0.3f },
                { "cutoff", 1600.0f }, { "filterEnvAmt", 2.6f }, { "filterAttack", 0.001f }, { "filterDecay", 0.3f },
                { "filterSustain", 0.0f }, { "filterRelease", 0.3f }, { "filterVel", 1.0f }, { "filterDrive", 25.0f },
                { "width", 0.7f }, { "gain", -12.0f },
                { "chorusRate", 0.8f }, { "chorusDepth", 40.0f }, { "chorusMix", 35.0f } },   // a chorus, as the sampled section's spread
              nullptr, nullptr,
              "1:1 2:0.8 3:0.65 4:0.55 5:0.45 6:0.38 7:0.32 8:0.27 9:0.23 10:0.2 11:0.17 12:0.15 14:0.12 16:0.1 18:0.08 20:0.06 22:0.05 24:0.04" },

            { "Swelling Brass Pad", "Pad", "A sawtooth that swells open over two seconds with a slow vibrato, after the brassy pads of early-1980s film scores; hold chords",
              { { "waveform", 3.0f }, { "noiseLevel", 3.0f },
                { "attack", 1.2f }, { "decay", 1.5f }, { "sustain", 0.85f }, { "release", 2.5f },
                { "cutoff", 600.0f }, { "filterRes", 15.0f }, { "filterEnvAmt", 2.2f }, { "filterAttack", 1.8f },
                { "filterDecay", 2.5f }, { "filterSustain", 0.6f }, { "filterRelease", 2.5f }, { "filterVel", 0.6f },
                { "lfoRate", 5.0f }, { "lfoPitch", 0.12f }, { "width", 0.8f }, { "gain", -12.0f },
                { "chorusRate", 0.4f }, { "chorusDepth", 50.0f }, { "chorusMix", 45.0f },   // an ensemble chorus
                { "atCutoff", 1.5f }, { "atVibrato", 25.0f } } },   // v1.16.2: press a held chord to open it and add vibrato

            // ── v1.13.0: the ring modulator, FM, CHARACTER and drawn CHOP depths ─────
            { "Ring Clang", "Percussion", "Ring modulation at RATIO 1.41 on a short noisy square: struck metal, a different clang on every note",
              { { "waveform", 1.0f }, { "noiseLevel", 25.0f }, { "ringRatio", 1.41f }, { "ringMix", 100.0f },
                { "attack", 0.001f }, { "decay", 0.35f }, { "sustain", 0.0f }, { "release", 0.3f },
                { "cutoff", 6000.0f }, { "width", 0.4f }, { "gain", -1.0f } } },

            { "Fixed Robot", "FX", "Ring modulation with TRACK off at 70 Hz: every note gets the same metallic, talking-robot buzz",
              { { "waveform", 3.0f }, { "ringTrack", 0.0f }, { "ringHz", 70.0f }, { "ringMix", 100.0f },
                { "attack", 0.01f }, { "decay", 0.2f }, { "sustain", 0.8f }, { "release", 0.2f },
                { "cutoff", 3000.0f }, { "gain", -3.0f } } },

            { "FM Electric Piano", "Keys", "FM at RATIO 1 with a low INDEX on a sine, the filter envelope standing in for an index envelope: a tine-like electric piano",
              { { "waveform", 0.0f }, { "fmIndex", 1.6f },
                { "attack", 0.002f }, { "decay", 1.8f }, { "sustain", 0.15f }, { "release", 0.5f },
                { "cutoff", 1800.0f }, { "filterEnvAmt", 2.0f }, { "filterAttack", 0.001f }, { "filterDecay", 0.6f },
                { "filterSustain", 0.2f }, { "filterRelease", 0.5f }, { "filterVel", 1.5f },
                { "lfoRate", 4.5f }, { "lfoAmp", 10.0f }, { "width", 0.5f }, { "gain", -9.0f } } },

            { "FM Bass", "Bass", "FM at RATIO 0.5 with a strong INDEX: a growling sub-octave bass with a bright, snappy attack",
              { { "waveform", 0.0f }, { "ringRatio", 0.5f }, { "fmIndex", 3.0f },
                { "attack", 0.002f }, { "decay", 0.4f }, { "sustain", 0.6f }, { "release", 0.1f },
                { "cutoff", 600.0f }, { "filterEnvAmt", 3.0f }, { "filterAttack", 0.001f }, { "filterDecay", 0.25f },
                { "filterSustain", 0.0f }, { "filterRelease", 0.1f }, { "filterVel", 1.0f }, { "width", 0.0f }, { "gain", 0.0f } } },

            { "FM Brass", "Lead", "FM at RATIO 1 with INDEX 2.5; the filter opens slowly, as a DX7 brass's index swells: play chords or a slow line",
              { { "waveform", 0.0f }, { "fmIndex", 2.5f },
                { "attack", 0.08f }, { "decay", 0.5f }, { "sustain", 0.8f }, { "release", 0.3f },
                { "cutoff", 900.0f }, { "filterEnvAmt", 2.2f }, { "filterAttack", 0.12f }, { "filterDecay", 0.6f },
                { "filterSustain", 0.55f }, { "filterRelease", 0.3f }, { "filterVel", 0.8f },
                { "lfoRate", 5.5f }, { "lfoPitch", 0.05f }, { "width", 0.4f }, { "gain", -10.0f } } },

            { "Warm Console", "Pad", "Sampled Pad through CHARACTER Analog Warmth at MIX 60%: rounder, darker, a little saturated; hold chords",
              { { "source", 1.0f }, { "smpRoot", 60.0f }, { "smpLoop", 1.0f }, { "smpStart", 0.0f },
                { "smpLoopStart", 0.25f }, { "smpLoopEnd", 0.75f }, { "smpXfade", 20.0f },
                { "attack", 0.8f }, { "decay", 0.6f }, { "sustain", 0.75f }, { "release", 2.0f },
                { "cutoff", 3000.0f }, { "width", 0.7f }, { "gain", -4.0f },
                { "characterType", 0.0f }, { "characterMix", 60.0f } } },

            { "Glass Choir", "Pad", "CUSTOM's vowel through CHARACTER Glass Harmonic: a choir behind glass; best around C3",
              { { "custom", 1.0f }, { "attack", 0.6f }, { "decay", 0.5f }, { "sustain", 0.8f }, { "release", 2.0f },
                { "cutoff", 6000.0f }, { "width", 0.7f }, { "gain", -9.5f },
                { "characterType", 2.0f }, { "characterMix", 70.0f } },
              nullptr, nullptr, "1:0.6 2:0.35 3:0.25 4:0.2 5:0.3 6:0.5 7:0.6 8:0.5 9:0.35 10:0.2 11:0.1 12:0.08" },

            { "Gated Ramp", "Sequence", "Drawn CHOP depths falling step by step, so the sawtooth's level ramps up across each cycle, sequenced: a rhythm inside every note",
              { { "waveform", 3.0f }, { "chopOvertone", 100.0f },
                { "attack", 0.005f }, { "decay", 0.2f }, { "sustain", 0.5f }, { "release", 0.12f },
                { "cutoff", 2500.0f }, { "filterRes", 30.0f },
                { "seqOn", 1.0f }, { "seqRate", 1.0f }, { "seqGate", 0.6f } },
              nullptr, nullptr, nullptr, "15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0" },

            // v1.14.0 "Feedback": one preset per route, and two that combine them (decision D9).
            { "Self-Oscillating Bell", "Keys", "-> PITCH and a comb tuned to 1.5 periods on a sine: the voice rings against itself, a bell with a metallic edge",
              { { "waveform", 0.0f }, { "fbPitch", 45.0f }, { "fbDelay", 55.0f }, { "fbTune", 1.5f },
                { "attack", 0.002f }, { "decay", 1.6f }, { "sustain", 0.0f }, { "release", 1.5f },
                { "cutoff", 9000.0f }, { "width", 0.7f }, { "gain", -6.0f } } },

            { "Feedback Growl", "Bass", "-> FOLD on a folded sawtooth: the drive moves with each wave, so the fold changes cycle by cycle and the bass growls",
              { { "waveform", 3.0f }, { "foldMix", 50.0f }, { "foldDrive", 3.0f }, { "fbFold", 60.0f }, { "fbPitch", 20.0f },
                { "attack", 0.005f }, { "decay", 0.4f }, { "sustain", 0.7f }, { "release", 0.2f },
                { "cutoff", 1200.0f }, { "filterRes", 30.0f }, { "width", 0.3f }, { "gain", 4.0f } } },

            { "Tuned Comb Pluck", "Keys", "A click of sawtooth into -> DELAY at 95%, tuned to the note: the comb rings on like a plucked string",
              { { "waveform", 3.0f }, { "fbDelay", 95.0f }, { "fbTune", 1.0f },
                { "attack", 0.001f }, { "decay", 0.04f }, { "sustain", 0.0f }, { "release", 0.05f },
                { "cutoff", 5000.0f }, { "width", 0.5f }, { "gain", 1.5f } } },

            { "Fold Scream", "Lead", "A square folded hard with -> FOLD and a negative -> PITCH: a lead that screams",
              { { "waveform", 1.0f }, { "foldMix", 80.0f }, { "foldDrive", 6.0f }, { "fbFold", 80.0f }, { "fbPitch", -30.0f },
                { "attack", 0.01f }, { "decay", 0.3f }, { "sustain", 0.8f }, { "release", 0.3f },
                { "cutoff", 3500.0f }, { "filterRes", 40.0f }, { "width", 0.4f }, { "gain", 2.0f } } },

            { "Breathing Drone", "Pad", "A sawtooth through -> DELAY at 80%, its comb damped and released by a slow LFO on the cutoff inside the loop",
              { { "waveform", 3.0f }, { "fbDelay", 80.0f }, { "fbTune", 1.0f }, { "lfoCutoff", 1.5f }, { "lfoRate", 0.1f },
                { "attack", 1.5f }, { "decay", 1.0f }, { "sustain", 0.8f }, { "release", 3.0f },
                { "cutoff", 1800.0f }, { "width", 1.0f }, { "gain", -8.0f } } },

            // v1.15.0 "Space": the pitch envelope and the effects (decision D10; names may change
            // after Julian's listening pass).
            { "Analog Kick", "Percussion", "A sine whose pitch drops three octaves in 60 ms: the thump of an analog drum machine's kick; play C1 to C2",
              { { "waveform", 0.0f }, { "pitchEnvAmount", 36.0f }, { "pitchEnvDecay", 60.0f },
                { "attack", 0.001f }, { "decay", 0.4f }, { "sustain", 0.0f }, { "release", 0.25f },
                { "cutoff", 20000.0f }, { "filterDrive", 20.0f }, { "width", 0.0f }, { "gain", -2.0f } } },

            { "Laser Zap", "FX", "A square that starts four octaves up and falls in a quarter second, with a quick ping-pong echo: a laser",
              { { "waveform", 1.0f }, { "pitchEnvAmount", 48.0f }, { "pitchEnvDecay", 250.0f },
                { "attack", 0.001f }, { "decay", 0.3f }, { "sustain", 0.0f }, { "release", 0.15f },
                { "cutoff", 6000.0f }, { "filterRes", 25.0f },
                { "echoSync", 1.0f }, { "echoDivision", 8.0f }, { "echoFeedback", 45.0f }, { "echoTone", 5000.0f },
                { "echoPingPong", 1.0f }, { "echoMix", 30.0f }, { "width", 0.3f }, { "gain", -10.0f } } },

            { "Dub Chord", "Keys", "A short, filtered chord stab thrown into a synced dotted-1/8 ping-pong echo that darkens as it repeats; play chords on the off-beat",
              { { "waveform", 3.0f }, { "attack", 0.002f }, { "decay", 0.18f }, { "sustain", 0.0f }, { "release", 0.12f },
                { "cutoff", 1400.0f }, { "filterRes", 35.0f }, { "filterEnvAmt", 1.2f }, { "filterDecay", 0.15f }, { "filterSustain", 0.0f },
                { "echoSync", 1.0f }, { "echoDivision", 4.0f }, { "echoFeedback", 62.0f }, { "echoTone", 1800.0f },
                { "echoPingPong", 1.0f }, { "echoMix", 45.0f }, { "width", 0.4f }, { "gain", -10.0f } } },

            { "Chorused Strings", "Pad", "Sawtooth strings, slow to rise, widened by the chorus: two swinging copies, after the string machines of the 1970s; hold chords",
              { { "waveform", 3.0f }, { "attack", 0.8f }, { "decay", 1.0f }, { "sustain", 0.9f }, { "release", 1.8f },
                { "cutoff", 2600.0f }, { "filterRes", 10.0f },
                { "chorusRate", 0.5f }, { "chorusDepth", 60.0f }, { "chorusMix", 50.0f }, { "width", 0.6f }, { "gain", -12.0f } } },

            { "Pitch-Drop Tom", "Percussion", "A sine and a little noise falling an octave in 180 ms, with a short echo: a tuned electronic tom; play C2 to C3",
              { { "waveform", 0.0f }, { "noiseLevel", 6.0f }, { "pitchEnvAmount", 12.0f }, { "pitchEnvDecay", 180.0f },
                { "attack", 0.001f }, { "decay", 0.5f }, { "sustain", 0.0f }, { "release", 0.3f },
                { "cutoff", 8000.0f }, { "echoSync", 1.0f }, { "echoDivision", 5.0f }, { "echoFeedback", 20.0f },
                { "echoTone", 3000.0f }, { "echoMix", 15.0f }, { "width", 0.2f }, { "gain", -3.0f } } },

            // v1.15.1 "Space": the reverb. Names may change after Julian's listening pass.
            { "Hall Pad", "Pad", "Slow sawtooth strings in a long hall: SIZE 80% gives a tail of several seconds, DAMPING 30% keeps the highs bright; hold chords",
              { { "waveform", 3.0f }, { "attack", 0.6f }, { "decay", 1.0f }, { "sustain", 0.9f }, { "release", 2.5f },
                { "cutoff", 3000.0f }, { "filterRes", 8.0f },
                { "chorusRate", 0.4f }, { "chorusDepth", 40.0f }, { "chorusMix", 30.0f },
                { "reverbSize", 80.0f }, { "reverbDamping", 30.0f }, { "reverbMix", 40.0f },
                { "width", 0.8f }, { "gain", -12.0f } } },

            { "Damped Room Keys", "Keys", "A short pluck in a small room: SIZE 25% and DAMPING 70% make the reverb dark and quick, so the note stays clear; play single notes",
              { { "waveform", 2.0f }, { "attack", 0.001f }, { "decay", 0.35f }, { "sustain", 0.2f }, { "release", 0.3f },
                { "cutoff", 4200.0f }, { "filterRes", 12.0f },
                { "reverbSize", 25.0f }, { "reverbDamping", 70.0f }, { "reverbMix", 30.0f },
                { "width", 0.4f }, { "gain", -8.0f } } },

            { "Swell Echo Wash", "FX", "A slow swell through a dotted-1/8 echo into the reverb: a wash that rises, hangs in the room and fades; hold a note, then let go",
              { { "waveform", 3.0f }, { "attack", 1.2f }, { "decay", 0.5f }, { "sustain", 0.7f }, { "release", 3.0f },
                { "cutoff", 2200.0f }, { "filterRes", 18.0f },
                { "echoSync", 1.0f }, { "echoDivision", 4.0f }, { "echoFeedback", 40.0f }, { "echoTone", 2500.0f },
                { "echoPingPong", 1.0f }, { "echoMix", 25.0f },
                { "reverbSize", 90.0f }, { "reverbDamping", 50.0f }, { "reverbMix", 35.0f },
                { "width", 0.9f }, { "gain", -12.0f } } },
            // v1.16.1 "Playing": velocity response. Names may change after Julian's listening pass.
            { "Touch FM Keys", "Keys", "An FM electric piano that answers your touch: soft notes stay round, hard ones bark (VEL on INDEX +5, on the filter +1.5 octaves); play C3 to C5 at different strengths",
              { { "waveform", 0.0f }, { "ringRatio", 1.0f }, { "fmIndex", 0.6f }, { "fmVel", 5.0f },
                { "attack", 0.002f }, { "decay", 1.4f }, { "sustain", 0.25f }, { "release", 0.5f },
                { "filterEnabled", 1.0f }, { "cutoff", 1800.0f }, { "filterRes", 8.0f }, { "filterVel", 1.5f },
                { "chorusRate", 0.6f }, { "chorusDepth", 30.0f }, { "chorusMix", 25.0f },
                { "width", 0.4f }, { "gain", -10.0f } } },

            { "Accent Fold Bass", "Sequence", "A bassline whose accents fold harder and drop in pitch, while every step is equally loud (AMP VEL 0%): velocity as a tone control",
              { { "waveform", 2.0f }, { "foldMix", 100.0f }, { "foldDrive", 1.5f }, { "foldVel", 5.0f },
                { "pitchVel", 7.0f }, { "pitchEnvDecay", 60.0f }, { "ampVel", 0.0f },
                { "attack", 0.003f }, { "decay", 0.2f }, { "sustain", 0.4f }, { "release", 0.1f },
                { "filterEnabled", 1.0f }, { "cutoff", 2400.0f }, { "filterRes", 15.0f }, { "width", 0.0f }, { "gain", -6.0f },
                { "seqOn", 1.0f }, { "seqRate", 1.0f }, { "seqGate", 0.45f } },
              "C2:127 C2:40 C3:60 C2:40 D#2:127 D#2:40 G2:60 A#2:90 "
              "C2:127 C2:40 C3:60 C2:40 F2:127 F2:40 G2:60 D#2:90" },
            // v1.16.2 "Hands": aftertouch and CHORD. Names may change after Julian's listening pass.
            { "Pressure Swell", "Pad", "Quiet until you press: aftertouch swells each note up, opens the filter two octaves and adds vibrato, as on a CS-80 (AT AMP 75%); for a keyboard with aftertouch",
              { { "waveform", 3.0f }, { "attack", 0.08f }, { "decay", 0.5f }, { "sustain", 1.0f }, { "release", 1.2f },
                { "filterEnabled", 1.0f }, { "cutoff", 500.0f }, { "filterRes", 20.0f },
                { "atAmp", 75.0f }, { "atCutoff", 2.0f }, { "atVibrato", 35.0f },
                { "chorusRate", 0.5f }, { "chorusDepth", 45.0f }, { "chorusMix", 35.0f },
                { "width", 0.7f }, { "gain", -10.0f } } },

            { "Minor Seventh Stabs", "Keys", "One key plays a minor seventh chord (CHORD Minor 7): short square stabs with an echo, for house and dub chords from single fingers",
              { { "waveform", 1.0f }, { "chord", 10.0f },
                { "attack", 0.002f }, { "decay", 0.25f }, { "sustain", 0.0f }, { "release", 0.15f },
                { "filterEnabled", 1.0f }, { "cutoff", 1400.0f }, { "filterRes", 25.0f }, { "filterEnvAmt", 1.5f },
                { "filterDecay", 0.2f }, { "filterSustain", 0.0f },
                { "echoSync", 1.0f }, { "echoDivision", 4.0f }, { "echoFeedback", 35.0f }, { "echoMix", 25.0f },
                { "width", 0.5f }, { "gain", -14.0f } } },

            { "Dorian Organ Chords", "Keys", "CHORD Diatonic in D Dorian: every white key plays its own triad of the mode (D gives Dm, G gives G, C gives C); hear how one scale's chords change colour",
              { { "waveform", 2.0f }, { "chord", 1.0f }, { "seqKey", 2.0f }, { "seqScale", 2.0f },
                { "attack", 0.01f }, { "decay", 0.3f }, { "sustain", 0.9f }, { "release", 0.2f },
                { "lfoRate", 6.0f }, { "lfoAmp", 15.0f },
                { "chorusRate", 1.2f }, { "chorusDepth", 60.0f }, { "chorusMix", 40.0f },
                { "width", 0.6f }, { "gain", -8.0f } } },

            // ── v1.16.5 "Movement": the cloud's spreads, FREEZE, SCAN SYNC, step chance, LFO FEEDBACK
            { "Frozen Choir", "Pad", "FREEZE holds the head on one vowel of the pad; PAN SPREAD scatters the grains across the stereo field. Move POS to scrub",
              { { "source", 2.0f }, { "grPos", 0.35f }, { "grScan", 0.15f }, { "grSize", 180.0f },
                { "grDensity", 40.0f }, { "grSpray", 0.12f }, { "grJitter", 6.0f },
                { "grSizeSpread", 50.0f }, { "grPanSpread", 85.0f }, { "grFreeze", 1.0f },
                { "attack", 1.2f }, { "decay", 0.5f }, { "sustain", 0.85f }, { "release", 3.0f },
                { "cutoff", 5000.0f }, { "reverbSize", 70.0f }, { "reverbMix", 30.0f },
                { "width", 0.8f }, { "gain", 1.0f } } },

            { "Tempo Cloud", "FX", "SCAN SYNC: the head crosses the whole pad in 2 bars at the host's tempo, restarting on the bar; hold a chord through a few bars",
              { { "source", 2.0f }, { "grPos", 0.0f }, { "grScan", 0.33f }, { "grScanSync", 1.0f },
                { "grSize", 60.0f }, { "grDensity", 60.0f }, { "grSpray", 0.05f }, { "grJitter", 4.0f },
                { "grSizeSpread", 30.0f }, { "grPanSpread", 50.0f },
                { "attack", 0.3f }, { "decay", 0.4f }, { "sustain", 0.8f }, { "release", 1.5f },
                { "echoSync", 1.0f }, { "echoDivision", 5.0f }, { "echoFeedback", 30.0f }, { "echoMix", 15.0f },
                { "width", 0.6f } } },

            { "Generative Bells", "Sequence", "A major-pentatonic bell line whose softer steps play by chance, so every cycle differs while a render from the same start repeats",
              { { "waveform", 0.0f }, { "ringRatio", 3.5f }, { "ringMix", 15.0f },
                { "attack", 0.002f }, { "decay", 1.2f }, { "sustain", 0.0f }, { "release", 1.5f },
                { "cutoff", 6000.0f },
                { "seqOn", 1.0f }, { "seqRate", 0.0f }, { "seqGate", 0.3f }, { "seqScale", 9.0f },
                { "echoSync", 1.0f }, { "echoDivision", 4.0f }, { "echoFeedback", 40.0f }, { "echoTone", 5000.0f },
                { "echoPingPong", 1.0f }, { "echoMix", 30.0f }, { "reverbMix", 20.0f },
                { "width", 0.7f }, { "gain", -8.0f } },
              "C5:110 E5:80?50 G5:90?70 -G5:80 A5:100 G5:70?40 E5:90?60 D5:80?50 "
              "C5:110 D5:70?40 E5:90?70 -E5:80 G4:100 A4:70?50 C5:90?60 -C5:80" },

            { "Broken Arp", "Sequence", "A sawtooth arpeggio with ties and slides; steps drop out by chance and a tie onto a skipped step ends there",
              { { "waveform", 3.0f }, { "attack", 0.003f }, { "decay", 0.2f }, { "sustain", 0.4f },
                { "release", 0.12f }, { "cutoff", 1800.0f }, { "filterEnvAmt", 2.0f }, { "filterDecay", 0.25f },
                { "filterRes", 30.0f }, { "width", 0.2f },
                { "seqOn", 1.0f }, { "seqRate", 1.0f }, { "seqGate", 0.5f }, { "glide", 50.0f } },
              "A3:120 C4:90?75 E4:100~ E4:80?60 A4:110/ G4:90?70 E4:100 C4:80?50 "
              "F3:120 A3:90?75 C4:100~ C4:80?60 E4:110/ D4:90?70 C4:100 A3:80?50" },

            { "Breathing Feedback", "FX", "LFO FEEDBACK swings the voice's feedback routes with a slow sine: the tone breathes from clean to growling and back",
              { { "waveform", 3.0f }, { "fbPitch", 40.0f }, { "fbFold", 35.0f },
                { "foldMix", 40.0f }, { "foldDrive", 2.5f },
                { "lfoShape", 0.0f }, { "lfoRate", 0.2f }, { "lfoFeedback", 80.0f },
                { "attack", 0.4f }, { "decay", 0.5f }, { "sustain", 0.8f }, { "release", 1.2f },
                { "cutoff", 3500.0f }, { "width", 0.5f }, { "gain", -3.0f } } },

            // ── v1.17.0 factory library: CHORD at work. Names may change after Julian's listening pass.
            { "One-Finger Strings", "Pad", "CHORD Major 7: one key plays a whole major-seventh string pad that slowly opens and closes (LFO on the cutoff); hold single keys from C3 to C4",
              { { "waveform", 3.0f }, { "chord", 9.0f },
                { "attack", 0.9f }, { "decay", 1.0f }, { "sustain", 0.9f }, { "release", 2.0f },
                { "filterEnabled", 1.0f }, { "cutoff", 1600.0f }, { "filterRes", 12.0f },
                { "lfoShape", 1.0f }, { "lfoRate", 0.15f }, { "lfoCutoff", 0.8f },
                { "chorusRate", 0.4f }, { "chorusDepth", 55.0f }, { "chorusMix", 45.0f },
                { "reverbSize", 75.0f }, { "reverbDamping", 40.0f }, { "reverbMix", 35.0f },
                { "width", 0.8f }, { "gain", -16.0f } } },

            { "Rave Minor Stab", "Keys", "CHORD Minor triad on a sawtooth with a snapping filter envelope and a room: the early-1990s rave stab from one finger; play short notes from C3 to C4",
              { { "waveform", 3.0f }, { "chord", 3.0f },
                { "attack", 0.001f }, { "decay", 0.35f }, { "sustain", 0.0f }, { "release", 0.25f },
                { "filterEnabled", 1.0f }, { "cutoff", 900.0f }, { "filterRes", 30.0f }, { "filterEnvAmt", 3.0f },
                { "filterAttack", 0.001f }, { "filterDecay", 0.25f }, { "filterSustain", 0.0f },
                { "reverbSize", 55.0f }, { "reverbDamping", 50.0f }, { "reverbMix", 25.0f },
                { "width", 0.6f }, { "gain", -13.0f } } },

            { "Major Key Progression", "Keys", "CHORD Diatonic in C major on FM keys: C, F, G and A play I, IV, V and vi, so one finger at a time plays a pop progression; every white key gives its own triad",
              { { "waveform", 0.0f }, { "fmIndex", 1.2f }, { "chord", 1.0f }, { "seqKey", 0.0f }, { "seqScale", 1.0f },
                { "attack", 0.002f }, { "decay", 1.6f }, { "sustain", 0.2f }, { "release", 0.6f },
                { "cutoff", 2200.0f }, { "filterEnvAmt", 1.5f }, { "filterAttack", 0.001f }, { "filterDecay", 0.6f },
                { "filterSustain", 0.2f }, { "filterRelease", 0.5f }, { "filterVel", 1.0f },
                { "chorusRate", 0.6f }, { "chorusDepth", 30.0f }, { "chorusMix", 25.0f },
                { "width", 0.5f }, { "gain", -12.0f } } },

            { "Harmonic Minor Pulse", "Sequence", "Layer mode: a 1/16 bass pulse in A harmonic minor while your keys add Diatonic chords over it; E gives E major (the scale's raised G#), the chord that pulls back to Am. Play A, D, E and F from A3 up",
              { { "waveform", 3.0f }, { "chord", 1.0f }, { "seqKey", 9.0f }, { "seqScale", 8.0f },
                { "attack", 0.002f }, { "decay", 0.3f }, { "sustain", 0.2f }, { "release", 0.2f },
                { "filterEnabled", 1.0f }, { "cutoff", 900.0f }, { "filterRes", 25.0f }, { "filterEnvAmt", 2.5f },
                { "filterAttack", 0.001f }, { "filterDecay", 0.2f }, { "filterSustain", 0.0f },
                { "reverbSize", 50.0f }, { "reverbMix", 15.0f },
                { "seqOn", 1.0f }, { "seqRate", 1.0f }, { "seqGate", 0.35f },
                { "width", 0.5f }, { "gain", -12.0f } },
              "A1:120 A1:60 A2:90 A1:60 A1:120 A1:60 E2:90 A1:60 "
              "F1:120 F1:60 F2:90 F1:60 E1:120 E1:60 G#1:100 B1:80" },

            { "Pressure Chord Swell", "Pad", "CHORD Sus4 with aftertouch: one key plays an open, unresolved chord that swells and brightens as you press (AT AMP 60%, AT CUTOFF 2.5 octaves); for a keyboard with aftertouch",
              { { "waveform", 3.0f }, { "chord", 7.0f },
                { "attack", 0.05f }, { "decay", 0.5f }, { "sustain", 1.0f }, { "release", 1.5f },
                { "filterEnabled", 1.0f }, { "cutoff", 450.0f }, { "filterRes", 22.0f },
                { "atAmp", 60.0f }, { "atCutoff", 2.5f },
                { "chorusRate", 0.3f }, { "chorusDepth", 40.0f }, { "chorusMix", 30.0f },
                { "reverbSize", 70.0f }, { "reverbDamping", 40.0f }, { "reverbMix", 30.0f },
                { "width", 0.7f }, { "gain", -12.0f } } },

            { "Grain Chord Cloud", "Pad", "CHORD Add 9 on the grain cloud: each of the chord's four notes is its own slowly scanning cloud, and PAN SPREAD scatters them across the stereo field; hold one key",
              { { "source", 2.0f }, { "chord", 13.0f },
                { "grPos", 0.5f }, { "grScan", 0.08f }, { "grSize", 120.0f }, { "grDensity", 30.0f },
                { "grSpray", 0.1f }, { "grJitter", 5.0f }, { "grSizeSpread", 40.0f }, { "grPanSpread", 90.0f },
                { "attack", 1.5f }, { "decay", 0.5f }, { "sustain", 0.9f }, { "release", 3.0f },
                { "cutoff", 4500.0f }, { "reverbSize", 75.0f }, { "reverbDamping", 40.0f }, { "reverbMix", 35.0f },
                { "width", 0.9f }, { "gain", -3.0f } } },

            // ── v1.17.0 factory library: the LFO's shapes and divisions, and the PITCH envelope's other
            // uses (rising, slow, a click). One modulator on one destination each, so the preset
            // teaches what that shape does. Names may change after Julian's listening pass.
            { "Square Octave Flip", "Lead", "A Square LFO on PITCH (+-12 semitones), synced to 1/4: the note jumps an octave below and an octave above every eighth note, so the key you hold is never heard; hold one key",
              { { "waveform", 3.0f }, { "attack", 0.005f }, { "decay", 0.3f }, { "sustain", 0.8f }, { "release", 0.2f },
                { "cutoff", 2500.0f }, { "filterRes", 20.0f },
                { "lfoShape", 2.0f }, { "lfoSync", 1.0f }, { "lfoDivision", 4.0f }, { "lfoPitch", 12.0f },
                { "width", 0.3f }, { "gain", -5.0f } } },

            { "Square Trance Gate", "Pad", "A Square LFO on AMP at 100%, synced to 1/8: a held chord chopped on and off in sixteenths, the trance gate; hold chords",
              { { "waveform", 3.0f }, { "attack", 0.3f }, { "decay", 0.5f }, { "sustain", 0.9f }, { "release", 1.0f },
                { "cutoff", 3000.0f }, { "filterRes", 15.0f },
                { "lfoShape", 2.0f }, { "lfoSync", 1.0f }, { "lfoDivision", 5.0f }, { "lfoAmp", 100.0f },
                { "chorusMix", 30.0f }, { "width", 0.8f }, { "gain", -13.0f } } },

            { "Saw Ramp Wah", "Keys", "A Saw LFO on a resonant CUTOFF (+-2 octaves), synced to 1/8T: the filter rises through each triplet eighth, then snaps shut; hold chords",
              { { "waveform", 3.0f }, { "attack", 0.005f }, { "decay", 0.4f }, { "sustain", 0.8f }, { "release", 0.3f },
                { "cutoff", 700.0f }, { "filterRes", 55.0f },
                { "lfoShape", 3.0f }, { "lfoSync", 1.0f }, { "lfoDivision", 7.0f }, { "lfoCutoff", 2.0f },
                { "width", 0.4f }, { "gain", -13.0f } } },

            { "Backwards Swell", "Pad", "A Saw LFO on AMP at 100%, synced to 1/2: every half bar fades in from silence and cuts off, like tape played backwards; hold chords",
              { { "waveform", 3.0f }, { "attack", 0.01f }, { "decay", 0.5f }, { "sustain", 1.0f }, { "release", 0.8f },
                { "cutoff", 2200.0f }, { "filterRes", 10.0f },
                { "lfoShape", 3.0f }, { "lfoSync", 1.0f }, { "lfoDivision", 3.0f }, { "lfoAmp", 100.0f },
                { "chorusMix", 35.0f }, { "width", 0.7f }, { "gain", -12.0f } } },

            { "Sample-and-Hold Burble", "Bass", "A Random LFO on a resonant CUTOFF (+-2.5 octaves), synced to 1/16: a new filter setting on every sixteenth, the classic sample-and-hold burble; hold low notes",
              { { "waveform", 3.0f }, { "attack", 0.005f }, { "decay", 0.2f }, { "sustain", 0.9f }, { "release", 0.15f },
                { "cutoff", 900.0f }, { "filterRes", 70.0f }, { "filterDrive", 20.0f },
                { "lfoShape", 4.0f }, { "lfoSync", 1.0f }, { "lfoDivision", 6.0f }, { "lfoCutoff", 2.5f },
                { "width", 0.0f }, { "gain", -10.0f } } },

            { "Computer Bleeps", "FX", "A Random LFO on PITCH (+-12 semitones), synced to 1/16T, on a square: a new pitch, in no scale, every triplet sixteenth, the film computer thinking; hold one key",
              { { "waveform", 1.0f }, { "attack", 0.002f }, { "decay", 0.1f }, { "sustain", 1.0f }, { "release", 0.1f },
                { "cutoff", 5000.0f },
                { "lfoShape", 4.0f }, { "lfoSync", 1.0f }, { "lfoDivision", 8.0f }, { "lfoPitch", 12.0f },
                { "width", 0.3f }, { "gain", -6.0f } } },

            { "Saw Siren", "FX", "A Saw LFO on PITCH (+-12 semitones), synced to 1 bar: the note climbs two octaves through each bar and drops back, a rising siren; hold one key",
              { { "waveform", 1.0f }, { "attack", 0.01f }, { "decay", 0.1f }, { "sustain", 1.0f }, { "release", 0.3f },
                { "cutoff", 3000.0f },
                { "lfoShape", 3.0f }, { "lfoSync", 1.0f }, { "lfoDivision", 2.0f }, { "lfoPitch", 12.0f },
                { "width", 0.3f }, { "gain", -5.0f } } },

            { "Random Drift Pad", "Pad", "A Random LFO on CUTOFF (+-1.5 octaves), synced to 2 bars: the pad holds one brightness, then jumps to a new one every two bars, sample and hold slowed down; hold chords",
              { { "waveform", 3.0f }, { "attack", 1.0f }, { "decay", 0.8f }, { "sustain", 0.9f }, { "release", 2.0f },
                { "cutoff", 1200.0f }, { "filterRes", 10.0f },
                { "lfoShape", 4.0f }, { "lfoSync", 1.0f }, { "lfoDivision", 1.0f }, { "lfoCutoff", 1.5f },
                { "chorusMix", 35.0f }, { "reverbMix", 25.0f }, { "width", 0.8f }, { "gain", -13.0f } } },

            { "Four-Bar Tide", "Pad", "A Sine LFO on CUTOFF (+-2 octaves), synced to 4 bars: the pad opens and closes once every four bars, in time with the phrase; hold chords",
              { { "waveform", 3.0f }, { "attack", 1.2f }, { "decay", 0.8f }, { "sustain", 0.9f }, { "release", 2.5f },
                { "cutoff", 900.0f }, { "filterRes", 15.0f },
                { "lfoShape", 0.0f }, { "lfoSync", 1.0f }, { "lfoDivision", 0.0f }, { "lfoCutoff", 2.0f },
                { "chorusMix", 40.0f }, { "reverbMix", 25.0f }, { "width", 0.9f }, { "gain", -14.0f } } },

            { "Rising Chirp", "FX", "PITCH AMOUNT -24: each note starts two octaves below and rises into its pitch in 80 ms, a chirp, Laser Zap backwards; play short notes from C5 up",
              { { "waveform", 1.0f }, { "pitchEnvAmount", -24.0f }, { "pitchEnvDecay", 80.0f },
                { "attack", 0.001f }, { "decay", 0.15f }, { "sustain", 0.0f }, { "release", 0.1f },
                { "cutoff", 6000.0f }, { "width", 0.2f }, { "gain", -6.0f } } },

            { "Swoop-Up Lead", "Lead", "PITCH AMOUNT -12 with a 600 ms DECAY: every note scoops up an octave into its pitch, as a singer or a slide guitar might; play slow melodies",
              { { "waveform", 3.0f }, { "pitchEnvAmount", -12.0f }, { "pitchEnvDecay", 600.0f },
                { "attack", 0.01f }, { "decay", 0.4f }, { "sustain", 0.8f }, { "release", 0.3f },
                { "cutoff", 3000.0f }, { "filterRes", 20.0f }, { "width", 0.3f }, { "gain", -6.0f } } },

            { "Pitch-Click Pluck", "Keys", "PITCH AMOUNT +24 with an 8 ms DECAY: the drop is too short to hear as a sweep and becomes the click of a pluck's attack; set AMOUNT to 0 to hear the click go",
              { { "waveform", 3.0f }, { "pitchEnvAmount", 24.0f }, { "pitchEnvDecay", 8.0f },
                { "attack", 0.001f }, { "decay", 0.35f }, { "sustain", 0.0f }, { "release", 0.3f },
                { "cutoff", 2500.0f }, { "filterEnvAmt", 2.0f }, { "filterAttack", 0.001f }, { "filterDecay", 0.2f },
                { "filterSustain", 0.0f }, { "width", 0.3f }, { "gain", -10.0f } } },

            // ── v1.17.0 factory library: the sequencer's rates, SWING, its own TEMPO, the Replace and
            // Transpose modes, HOLD, and the scales no preset used. Each pattern is written in its
            // scale (a preset's SCALE does not refill the steps). Names may change after Julian's
            // listening pass.
            { "Swung Blues Bass", "Sequence", "E blues on a round sawtooth bass, 1/16 with SWING 60%: every second step is late, so the line shuffles; turn SWING to 0 to hear it straighten",
              { { "waveform", 3.0f }, { "attack", 0.003f }, { "decay", 0.2f }, { "sustain", 0.4f }, { "release", 0.1f },
                { "cutoff", 900.0f }, { "filterRes", 25.0f }, { "filterEnvAmt", 1.5f }, { "filterDecay", 0.15f }, { "filterSustain", 0.0f },
                { "seqOn", 1.0f }, { "seqRate", 1.0f }, { "seqGate", 0.5f }, { "seqSwing", 0.6f },
                { "seqKey", 4.0f }, { "seqScale", 11.0f }, { "width", 0.0f }, { "gain", -8.0f } },
              "E2:120 E2:70 G2:90 -G2:60 A2:100 A#2:80 B2:110 -B2:60 "
              "D3:100 B2:80 A2:90 G2:70 E2:120 -E2:60 D2:90 E2:80" },

            { "Phrygian Triplets", "Sequence", "E Phrygian in 1/8T: three plucks to a beat, and the flat second (F over E) that gives the mode its Spanish colour",
              { { "waveform", 2.0f }, { "foldMix", 30.0f }, { "foldDrive", 2.0f },
                { "attack", 0.002f }, { "decay", 0.35f }, { "sustain", 0.0f }, { "release", 0.25f },
                { "cutoff", 4000.0f },
                { "seqOn", 1.0f }, { "seqRate", 3.0f }, { "seqGate", 0.6f },
                { "seqKey", 4.0f }, { "seqScale", 3.0f }, { "reverbMix", 15.0f }, { "width", 0.4f }, { "gain", -6.0f } },
              "E3:120 F3:90 E3:80 G3:100 F3:80 E3:70 A3:110 G3:90 "
              "F3:80 E3:120 D3:80 C3:70 D3:100 E3:90 F3:80 E3:70" },

            { "Lydian Rolls", "Sequence", "F Lydian in 1/32: a fast, glassy roll whose raised fourth (B over F) floats; 1/32 is twice as fast as 1/16",
              { { "waveform", 0.0f }, { "ringRatio", 2.0f }, { "ringMix", 20.0f },
                { "attack", 0.001f }, { "decay", 0.25f }, { "sustain", 0.0f }, { "release", 0.3f },
                { "cutoff", 7000.0f },
                { "seqOn", 1.0f }, { "seqRate", 2.0f }, { "seqGate", 0.5f },
                { "seqKey", 5.0f }, { "seqScale", 4.0f }, { "reverbMix", 25.0f }, { "width", 0.7f }, { "gain", -8.0f } },
              "F4:110 A4:70 C5:90 E5:70 B4:100 C5:70 A4:90 G4:70 "
              "F4:110 A4:70 C5:90 E5:70 G5:100 E5:70 B4:90 A4:70" },

            { "Mixolydian Shuffle", "Sequence", "G Mixolydian in 1/16T: six notes to a beat on an organ-like square, with the flat seventh (F over G) of rock and blues",
              { { "waveform", 1.0f }, { "attack", 0.002f }, { "decay", 0.2f }, { "sustain", 0.5f }, { "release", 0.1f },
                { "cutoff", 2500.0f }, { "filterRes", 10.0f },
                { "seqOn", 1.0f }, { "seqRate", 4.0f }, { "seqGate", 0.6f },
                { "seqKey", 7.0f }, { "seqScale", 5.0f }, { "width", 0.4f }, { "gain", -10.0f } },
              "G3:120 B3:80 D4:90 F4:100 D4:80 B3:70 G3:120 A3:80 "
              "C4:90 E4:100 C4:80 A3:70 F3:110 A3:80 C4:90 D4:100" },

            { "Locrian Clock", "Sequence", "B Locrian on its own clock: SYNC off and TEMPO 76, so it keeps its slow tempo whatever the DAW's; Transpose mode, so hold C4 to start it; the flat fifth (F over B) never settles",
              { { "waveform", 3.0f }, { "attack", 0.003f }, { "decay", 0.3f }, { "sustain", 0.3f }, { "release", 0.2f },
                { "cutoff", 700.0f }, { "filterRes", 35.0f }, { "filterEnvAmt", 2.0f }, { "filterDecay", 0.25f }, { "filterSustain", 0.0f },
                { "seqOn", 1.0f }, { "seqSync", 0.0f }, { "seqTempo", 76.0f }, { "seqRate", 1.0f }, { "seqGate", 0.5f }, { "seqMode", 2.0f },
                { "seqKey", 11.0f }, { "seqScale", 7.0f }, { "width", 0.2f }, { "gain", -8.0f } },
              "B2:120 -B2:60 C3:90 B2:80 F3:110 -F3:60 E3:80 D3:70 "
              "B2:120 -B2:60 C3:90 D3:80 F3:110 E3:80 C3:70 -C3:60" },

            { "Whole-Tone Dream", "Sequence", "C whole tone in Replace mode: six notes a whole step apart, no home note, a dream sequence; while it runs the keyboard plays nothing",
              { { "waveform", 2.0f }, { "attack", 0.005f }, { "decay", 0.8f }, { "sustain", 0.2f }, { "release", 0.8f },
                { "cutoff", 5000.0f },
                { "seqOn", 1.0f }, { "seqRate", 0.0f }, { "seqGate", 0.7f }, { "seqMode", 1.0f },
                { "seqKey", 0.0f }, { "seqScale", 12.0f }, { "chorusMix", 30.0f }, { "reverbMix", 30.0f },
                { "width", 0.8f }, { "gain", -8.0f } },
              "C4:100 E4:70 G#4:90 E4:70 D4:100 F#4:70 A#4:90 F#4:70 "
              "C5:100 G#4:70 E4:90 C4:70 A#3:100 D4:70 F#4:90 D4:70" },

            { "Latched Transpose", "Sequence", "Transpose mode with HOLD: tap a key once and an A natural minor riff keeps playing from it (C4 as written, D4 a step up) until you tap another",
              { { "waveform", 3.0f }, { "attack", 0.003f }, { "decay", 0.2f }, { "sustain", 0.4f }, { "release", 0.12f },
                { "cutoff", 1200.0f }, { "filterRes", 30.0f }, { "filterEnvAmt", 2.0f }, { "filterDecay", 0.18f }, { "filterSustain", 0.0f },
                { "seqOn", 1.0f }, { "seqRate", 1.0f }, { "seqGate", 0.45f }, { "seqMode", 2.0f }, { "hold", 1.0f },
                { "seqKey", 9.0f }, { "seqScale", 6.0f }, { "width", 0.2f }, { "gain", -8.0f } },
              "A2:120 -A2:60 A3:90 A2:80 C3:100 -C3:60 E3:90 A2:80 "
              "G2:110 -G2:60 G3:90 G2:80 F2:100 -F2:60 E3:90 E2:80" },

            // ── v1.17.0 factory library: the sample's ROOT, START and loop modes, the Notch filter, the
            // CHARACTER types, the echo's free TIME, ping-pong off and its divisions, FEEDBACK VEL and
            // the CHORD types no preset used. Names may change after Julian's listening pass.
            { "Pad One-Shot", "Keys", "The built-in pad read once (One-shot) from START 30% to its end, ROOT C3: C3 plays the recording at its own pitch, higher keys read it faster and end sooner",
              { { "source", 1.0f }, { "smpRoot", 48.0f }, { "smpLoop", 0.0f }, { "smpStart", 0.3f },
                { "attack", 0.005f }, { "decay", 1.0f }, { "sustain", 1.0f }, { "release", 0.5f },
                { "cutoff", 6000.0f }, { "width", 0.6f }, { "gain", -8.0f } } },

            { "Pad Release Tail", "Pad", "Loop until release: the pad loops its middle half while you hold the key, then reads on to the recording's end as the 3 s release fades; hold chords, then let go",
              { { "source", 1.0f }, { "smpRoot", 60.0f }, { "smpLoop", 2.0f }, { "smpStart", 0.0f },
                { "smpLoopStart", 0.25f }, { "smpLoopEnd", 0.75f }, { "smpXfade", 20.0f },
                { "attack", 0.5f }, { "decay", 0.5f }, { "sustain", 0.85f }, { "release", 3.0f },
                { "cutoff", 4000.0f }, { "width", 0.7f }, { "gain", -8.0f } } },

            { "Notch Sweep", "Pad", "A sawtooth through the Notch filter, its notch swept by a slow Triangle LFO: a hole moving up and down through the harmonics, like a phaser; hold chords",
              { { "waveform", 3.0f }, { "attack", 0.6f }, { "decay", 0.5f }, { "sustain", 0.9f }, { "release", 1.5f },
                { "filterMode", 3.0f }, { "cutoff", 1000.0f }, { "filterRes", 40.0f },
                { "lfoShape", 1.0f }, { "lfoRate", 0.15f }, { "lfoCutoff", 2.0f },
                { "width", 0.7f }, { "gain", -11.0f } } },

            { "Tape Slap Keys", "Keys", "CHARACTER Tape Slap and a slapback echo on its own clock (SYNC off, TIME 110 ms, one repeat, PING-PONG off): dull, soft keys with a 1950s echo",
              { { "waveform", 2.0f }, { "foldMix", 20.0f }, { "foldDrive", 2.0f },
                { "attack", 0.002f }, { "decay", 0.6f }, { "sustain", 0.3f }, { "release", 0.3f },
                { "cutoff", 5000.0f }, { "characterType", 1.0f }, { "characterMix", 100.0f },
                { "echoSync", 0.0f }, { "echoTime", 110.0f }, { "echoFeedback", 10.0f }, { "echoPingPong", 0.0f },
                { "echoMix", 35.0f }, { "width", 0.3f }, { "gain", -8.0f } } },

            { "Klang Brass", "Lead", "CHARACTER Metallic Klang at 100% on a soft square: the strongest odd harmonics, so loud notes turn hard and brassy while soft ones stay round",
              { { "waveform", 1.0f }, { "attack", 0.04f }, { "decay", 0.4f }, { "sustain", 0.8f }, { "release", 0.3f },
                { "cutoff", 1800.0f }, { "filterEnvAmt", 1.0f }, { "filterAttack", 0.05f }, { "filterDecay", 0.4f },
                { "characterType", 3.0f }, { "characterMix", 100.0f }, { "width", 0.3f }, { "gain", -10.0f } } },

            { "Sub Octave Saturator", "Bass", "CHARACTER Sub Octave at 100% on a sine bass: despite its name it adds no octave below, but odd harmonics that thicken the sine as you play harder",
              { { "waveform", 0.0f }, { "attack", 0.005f }, { "decay", 0.3f }, { "sustain", 0.8f }, { "release", 0.2f },
                { "cutoff", 2000.0f }, { "characterType", 4.0f }, { "characterMix", 100.0f },
                { "width", 0.0f }, { "gain", -4.0f } } },

            { "Bitecrushed Lead", "Lead", "A bright sawtooth lead with CHARACTER Bitecrusher at 80%: a subtle colour, because the sawtooth's own harmonics hide most of what it adds; loud chords bring out a little more",
              { { "waveform", 3.0f }, { "attack", 0.005f }, { "decay", 0.3f }, { "sustain", 0.7f }, { "release", 0.2f },
                { "cutoff", 4000.0f }, { "filterRes", 15.0f },
                { "characterType", 5.0f }, { "characterMix", 80.0f }, { "width", 0.3f }, { "gain", -6.0f } } },

            { "Velocity Growl", "Bass", "FEEDBACK VEL +100%: the -> PITCH and -> FOLD routes feed back up to twice as hard on hard notes, so a soft note is round and a hard one growls",
              { { "waveform", 3.0f }, { "fbPitch", 25.0f }, { "fbFold", 35.0f }, { "foldMix", 50.0f }, { "foldDrive", 2.5f },
                { "feedbackVel", 100.0f },
                { "attack", 0.004f }, { "decay", 0.3f }, { "sustain", 0.6f }, { "release", 0.15f },
                { "cutoff", 2000.0f }, { "width", 0.0f }, { "gain", -3.0f } } },

            { "Major Triad Brass", "Keys", "CHORD Major triad: one key plays a major triad (root, major third, fifth) on brassy sawtooths, with an echo synced to 1/4; play short notes",
              { { "waveform", 3.0f }, { "chord", 2.0f },
                { "attack", 0.03f }, { "decay", 0.4f }, { "sustain", 0.6f }, { "release", 0.25f },
                { "cutoff", 1500.0f }, { "filterEnvAmt", 1.5f }, { "filterAttack", 0.04f }, { "filterDecay", 0.3f },
                { "echoDivision", 2.0f }, { "echoFeedback", 30.0f }, { "echoMix", 20.0f },
                { "width", 0.5f }, { "gain", -14.0f } } },

            { "Diminished Tension", "Keys", "CHORD Dim triad: a minor third and a flat fifth, the tense chord of a film's suspense, with an echo in 1/4 triplets; play slow chords",
              { { "waveform", 3.0f }, { "chord", 4.0f },
                { "attack", 0.01f }, { "decay", 0.8f }, { "sustain", 0.3f }, { "release", 0.6f },
                { "cutoff", 1200.0f }, { "filterRes", 20.0f },
                { "echoDivision", 3.0f }, { "echoFeedback", 35.0f }, { "echoMix", 25.0f },
                { "width", 0.5f }, { "gain", -14.0f } } },

            { "Augmented Dream", "Pad", "CHORD Aug triad triad: two major thirds stacked, a sharp fifth that floats with no home, with a long echo synced to 1/2 and a reverb; hold single keys",
              { { "waveform", 2.0f }, { "chord", 5.0f },
                { "attack", 0.8f }, { "decay", 1.0f }, { "sustain", 0.8f }, { "release", 2.0f },
                { "cutoff", 3500.0f }, { "chorusMix", 30.0f },
                { "echoDivision", 0.0f }, { "echoFeedback", 40.0f }, { "echoMix", 25.0f }, { "reverbMix", 25.0f },
                { "width", 0.8f }, { "gain", -12.0f } } },

            { "Sus2 Pluck", "Keys", "CHORD Sus2: the root, the second and the fifth, an open chord with no third, plucked through an echo synced to a dotted 1/16",
              { { "waveform", 3.0f }, { "chord", 6.0f },
                { "attack", 0.001f }, { "decay", 0.3f }, { "sustain", 0.0f }, { "release", 0.25f },
                { "cutoff", 1200.0f }, { "filterRes", 25.0f }, { "filterEnvAmt", 2.5f }, { "filterAttack", 0.001f },
                { "filterDecay", 0.2f }, { "filterSustain", 0.0f },
                { "echoDivision", 7.0f }, { "echoFeedback", 45.0f }, { "echoMix", 30.0f },
                { "width", 0.6f }, { "gain", -14.0f } } },

            { "Dominant Seventh Keys", "Keys", "CHORD Dom 7: a major triad with a flat seventh, the chord that wants to move on (the blues' chord), on FM keys with an echo synced to a dotted 1/4",
              { { "waveform", 0.0f }, { "fmIndex", 1.5f }, { "chord", 8.0f },
                { "attack", 0.002f }, { "decay", 1.2f }, { "sustain", 0.2f }, { "release", 0.5f },
                { "cutoff", 3000.0f }, { "echoDivision", 1.0f }, { "echoFeedback", 30.0f }, { "echoMix", 20.0f },
                { "width", 0.5f }, { "gain", -12.0f } } },

            { "Half-Diminished Pad", "Pad", "CHORD Min7b5: a diminished triad with a minor seventh, the jazz ii of a minor key, as a soft pad with an echo in 1/8 triplets; hold single keys",
              { { "waveform", 3.0f }, { "chord", 11.0f },
                { "attack", 0.7f }, { "decay", 0.8f }, { "sustain", 0.8f }, { "release", 1.8f },
                { "cutoff", 1400.0f }, { "chorusMix", 35.0f },
                { "echoDivision", 6.0f }, { "echoFeedback", 35.0f }, { "echoMix", 20.0f },
                { "width", 0.8f }, { "gain", -12.0f } } },

            { "Silent Film Dim7", "Keys", "CHORD Dim 7: four notes a minor third apart, the villain's chord of silent films, with a fast Triangle tremolo (LFO AMP 50% at 7 Hz); strike single keys",
              { { "waveform", 2.0f }, { "chord", 12.0f },
                { "attack", 0.002f }, { "decay", 1.5f }, { "sustain", 0.4f }, { "release", 0.6f },
                { "cutoff", 4000.0f }, { "lfoShape", 1.0f }, { "lfoRate", 7.0f }, { "lfoAmp", 50.0f },
                { "width", 0.4f }, { "gain", -12.0f } } },

            // v1.17.0: CHORD STEPS, the manual's "Sequenced chord progression" recipe: four steps
            // play I vi IV V as Diatonic triads, and F slides into G voice by voice.
            { "Sequenced Chord Progression", "Sequence", "CHORD Diatonic with STEPS lit: four steps play C, Am, F and G in C major, and F slides into G voice by voice; it starts on load, then try SCALE Dorian",
              { { "waveform", 3.0f }, { "attack", 0.01f }, { "decay", 0.4f }, { "sustain", 0.6f }, { "release", 0.3f },
                { "cutoff", 1800.0f }, { "filterRes", 20.0f }, { "glide", 120.0f }, { "chorusMix", 30.0f },
                { "chord", 1.0f }, { "chordSteps", 1.0f }, { "seqKey", 0.0f }, { "seqScale", 1.0f },
                { "seqOn", 1.0f }, { "seqRate", 0.0f }, { "seqTempo", 90.0f }, { "seqGate", 0.9f }, { "seqLength", 4.0f },
                { "width", 0.6f }, { "gain", -6.0f } },
              "C3:100 A2:100 F2:100/ G2:100 -C3 -C3 -C3 -C3 -C3 -C3 -C3 -C3 -C3 -C3 -C3 -C3" },

            // v1.17.3: the SHAPE strip's HEARD line. Two sounds to watch there: the faint line is
            // the saw you built, the bright one what the filter and the ring make of it.
            { "Resonant Saw Sweep", "Lead", "A slow LFO sweeps a resonant low-pass over a saw: hold a low key and watch the SHAPE strip, where the bright HEARD line rounds off and rings while the faint saw stays put",
              { { "waveform", 3.0f }, { "attack", 0.01f }, { "decay", 0.3f }, { "sustain", 0.9f }, { "release", 0.4f },
                { "cutoff", 900.0f }, { "filterRes", 85.0f }, { "lfoShape", 1.0f }, { "lfoRate", 0.25f }, { "lfoCutoff", 2.0f },
                { "width", 0.3f }, { "gain", -10.0f } } },

            { "Ring Beat Organ", "Keys", "RING at RATIO 1.5 and MIX 60% on a sine: the cycle beats against the carrier, so the SHAPE strip's HEARD line changes from cycle to cycle while the built sine stands still",
              { { "waveform", 0.0f }, { "ringRatio", 1.5f }, { "ringMix", 60.0f },
                { "attack", 0.005f }, { "decay", 0.5f }, { "sustain", 0.8f }, { "release", 0.3f },
                { "filterEnabled", 0.0f }, { "chorusMix", 20.0f },
                { "width", 0.5f }, { "gain", -6.5f } } },

            // v1.18.0: the code panel. Two sounds built to be taken apart with [CODE] on: one
            // knob, a few lines of C++, and a change you can hear as the value in them moves.
            { "Code: Cutoff by Hand", "Lead", "With [CODE] on, hold a low key and turn CUTOFF slowly: the panel shows g = tan(pi * cutoffHz / sampleRate) with your cutoff filled in, and the resonant saw opens as g grows",
              { { "waveform", 3.0f }, { "attack", 0.01f }, { "decay", 0.3f }, { "sustain", 1.0f }, { "release", 0.4f },
                { "cutoff", 300.0f }, { "filterRes", 70.0f },
                { "width", 0.3f }, { "gain", -10.0f } } },

            { "Code: Fold by Hand", "Keys", "With [CODE] on, hold a key and raise FOLD DRIVE from 1: the panel shows fastSin(halfPi * c * x) with your drive as c; past 1 the sine's peaks fold back and the SHAPE strip grows new ripples",
              { { "waveform", 0.0f }, { "foldMix", 100.0f }, { "foldDrive", 1.0f },
                { "attack", 0.01f }, { "decay", 0.3f }, { "sustain", 1.0f }, { "release", 0.4f },
                { "filterEnabled", 0.0f },
                { "width", 0.3f }, { "gain", -8.0f } } },
            // The Bass and Percussion gaps, programs 105-115: each shows how one waveform is built.
            { "Drive Sub", "Bass", "A plain sine pushed into FILTER DRIVE: the saturation adds odd harmonics, so a pure sub can be heard on small speakers; play C1 to C2",
              { { "waveform", 0.0f }, { "attack", 0.004f }, { "decay", 0.3f }, { "sustain", 0.85f }, { "release", 0.15f },
                { "cutoff", 700.0f }, { "filterDrive", 65.0f }, { "voiceCount", 1.0f }, { "width", 0.0f }, { "gain", -1.0f } } },

            { "Reese", "Bass", "A saw thickened by a slow, deep CHORUS: the copies drift apart in pitch and beat against each other, the moving growl of drum and bass; hold C1 to C2",
              { { "waveform", 3.0f }, { "attack", 0.01f }, { "decay", 0.3f }, { "sustain", 0.9f }, { "release", 0.3f },
                { "cutoff", 650.0f }, { "filterRes", 15.0f }, { "chorusRate", 0.3f }, { "chorusDepth", 85.0f }, { "chorusMix", 75.0f },
                { "width", 0.7f }, { "gain", -9.0f } } },

            { "Acid", "Bass", "A saw through a resonant low-pass whose envelope snaps shut, with glide on the slid steps of the pattern: the 303 squelch; it starts on load, try turning CUTOFF and RESONANCE",
              { { "waveform", 3.0f }, { "attack", 0.003f }, { "decay", 0.25f }, { "sustain", 0.7f }, { "release", 0.08f },
                { "cutoff", 350.0f }, { "filterRes", 78.0f }, { "filterDrive", 25.0f }, { "filterEnvAmt", 3.2f },
                { "filterAttack", 0.001f }, { "filterDecay", 0.22f }, { "filterSustain", 0.0f }, { "filterRelease", 0.1f },
                { "voiceCount", 1.0f }, { "legato", 1.0f }, { "glide", 55.0f },
                { "seqOn", 1.0f }, { "seqRate", 1.0f }, { "seqTempo", 124.0f }, { "seqGate", 0.55f },
                { "width", 0.0f }, { "gain", -9.0f } },
              "C2:110 C2:70 C3:100/ C2:85 -C2 C2:110 D#2:90/ C2:80 "
              "C2:110 -C2 C3:100 C3:70/ A#2:95 G2:90 C2:110 D#2:80/" },

            { "Wub", "Bass", "A triangle LFO synced to 1/8 opens and closes a resonant low-pass over a saw: the wobble of dubstep, locked to the tempo; hold a low key",
              { { "waveform", 3.0f }, { "attack", 0.005f }, { "decay", 0.2f }, { "sustain", 0.9f }, { "release", 0.15f },
                { "cutoff", 500.0f }, { "filterRes", 55.0f }, { "filterDrive", 20.0f },
                { "lfoShape", 1.0f }, { "lfoSync", 1.0f }, { "lfoDivision", 5.0f }, { "lfoCutoff", 2.5f },
                { "voiceCount", 1.0f }, { "width", 0.0f }, { "gain", -6.0f } } },

            { "Pluck Bass", "Bass", "A saw whose filter envelope opens and shuts within 150 ms: the note starts bright and goes dark at once, a plucked bass; play C1 to C3",
              { { "waveform", 3.0f }, { "attack", 0.002f }, { "decay", 0.35f }, { "sustain", 0.0f }, { "release", 0.12f },
                { "cutoff", 160.0f }, { "filterRes", 25.0f }, { "filterEnvAmt", 3.6f }, { "filterAttack", 0.001f },
                { "filterDecay", 0.15f }, { "filterSustain", 0.0f }, { "filterRelease", 0.1f }, { "filterVel", 1.0f },
                { "voiceCount", 1.0f }, { "width", 0.0f }, { "gain", -4.0f } } },

            { "Crush Bass", "Bass", "A saw through CHARACTER Bitecrusher at 60%: the steps in its wave add gritty digital overtones above the low-passed body; play C1 to C2",
              { { "waveform", 3.0f }, { "attack", 0.004f }, { "decay", 0.3f }, { "sustain", 0.8f }, { "release", 0.12f },
                { "cutoff", 1400.0f }, { "characterType", 5.0f }, { "characterMix", 60.0f },
                { "voiceCount", 1.0f }, { "width", 0.0f }, { "gain", -2.0f } } },

            { "808 Kick", "Percussion", "A sine that falls 18 semitones in 120 ms and then rings for a second, with a little drive: the long, booming 808 kick; play C1 to C2",
              { { "waveform", 0.0f }, { "pitchEnvAmount", 18.0f }, { "pitchEnvDecay", 120.0f },
                { "attack", 0.001f }, { "decay", 1.1f }, { "sustain", 0.0f }, { "release", 0.4f },
                { "cutoff", 5000.0f }, { "filterDrive", 35.0f }, { "voiceCount", 1.0f }, { "width", 0.0f }, { "gain", -1.0f } } },

            { "Snare", "Percussion", "The Random source plus noise under a band-pass: a burst of unpitched rattle with no tone to it; it plays a backbeat with a quiet ghost note on load",
              { { "source", 3.0f }, { "noiseLevel", 55.0f }, { "pitchEnvAmount", 7.0f }, { "pitchEnvDecay", 40.0f },
                { "attack", 0.001f }, { "decay", 0.16f }, { "sustain", 0.0f }, { "release", 0.1f },
                { "filterMode", 2.0f }, { "cutoff", 2400.0f }, { "filterRes", 20.0f },
                { "seqOn", 1.0f }, { "seqRate", 1.0f }, { "seqTempo", 100.0f }, { "seqGate", 0.3f },
                { "width", 0.2f }, { "gain", -1.5f } },
              "-C3 -C3 -C3 -C3 C3:120 -C3 -C3 C3:35?50 -C3 -C3 -C3 -C3 C3:120 -C3 C3:50?60 -C3" },

            { "Open Hat", "Percussion", "Noise through a high-pass with a 300 ms decay: the hiss of an open hi-hat; it plays on the off-beats on load, to sit against the Closed Hat Loop",
              { { "noiseLevel", 100.0f }, { "attack", 0.001f }, { "decay", 0.3f }, { "sustain", 0.0f }, { "release", 0.12f },
                { "filterMode", 1.0f }, { "cutoff", 6500.0f }, { "filterRes", 10.0f }, { "voiceCount", 3.0f },
                { "seqOn", 1.0f }, { "seqRate", 1.0f }, { "seqTempo", 110.0f }, { "seqGate", 0.4f },
                { "width", 0.5f }, { "gain", -3.0f } },
              "-C4 -C4 C4:100 -C4 -C4 -C4 C4:90 -C4 -C4 -C4 C4:100 -C4 -C4 -C4 C4:95 C4:60" },

            { "Cowbell", "Percussion", "Two squares a fifth apart, ring-modulated at RATIO 1.48 and band-passed: the clanking two-tone cowbell of the 808; play C4 to C5",
              { { "waveform", 1.0f }, { "ringRatio", 1.48f }, { "ringMix", 80.0f },
                { "attack", 0.001f }, { "decay", 0.28f }, { "sustain", 0.0f }, { "release", 0.15f },
                { "filterMode", 2.0f }, { "cutoff", 1200.0f }, { "filterRes", 30.0f },
                { "voiceCount", 4.0f }, { "width", 0.1f }, { "gain", -2.0f } } },

            { "Clap", "Percussion", "Band-passed noise burst repeated by a 20 ms echo: the repeats are the hands landing one after another; it plays on beats 2 and 4 with a late ghost clap on load",
              { { "noiseLevel", 100.0f }, { "attack", 0.001f }, { "decay", 0.09f }, { "sustain", 0.0f }, { "release", 0.2f },
                { "filterMode", 2.0f }, { "cutoff", 1300.0f }, { "filterRes", 25.0f },
                { "echoSync", 0.0f }, { "echoTime", 20.0f }, { "echoFeedback", 55.0f }, { "echoTone", 5000.0f },
                { "echoPingPong", 0.0f }, { "echoMix", 45.0f },
                { "seqOn", 1.0f }, { "seqRate", 1.0f }, { "seqTempo", 100.0f }, { "seqGate", 0.3f },
                { "width", 0.4f }, { "gain", 3.0f } },
              "-C4 -C4 -C4 -C4 C4:120 -C4 -C4 -C4 -C4 -C4 -C4 -C4 C4:120 -C4 -C4 C4:50?40" },

            // v1.18.2: scale-only chords and the Harmony header, programs 116-124. A fixed CHORD with SCALE on
            // keeps a key or step silent when its chord leaves the scale; these set KEY and SCALE themselves.
            // seqKey 2 D, 9 A, 5 F; seqScale 2 Dorian, 4 Lydian, 5 Mixolydian, 8 Harmonic minor, 12 Whole tone.
            { "Dorian Gaps", "Sequence", "Minor 7 CHORD STEPS in A Dorian: only A, B and E make a Minor 7 inside the scale, so steps whose chord leaves the scale stay silent and the gaps are the rhythm; watch the header turn amber on them",
              { { "waveform", 3.0f }, { "attack", 0.004f }, { "decay", 0.35f }, { "sustain", 0.2f }, { "release", 0.25f },
                { "cutoff", 2200.0f }, { "filterRes", 15.0f }, { "chorusMix", 25.0f }, { "echoMix", 18.0f },
                { "chord", 10.0f }, { "chordSteps", 1.0f }, { "seqKey", 9.0f }, { "seqScale", 2.0f },
                { "seqOn", 1.0f }, { "seqRate", 1.0f }, { "seqTempo", 112.0f }, { "seqGate", 0.6f },
                { "width", 0.6f }, { "gain", -10.5f } },
              "C3:80 A2:100 A2:70 B2:90 E3:100 D3:70 A2:90 G2:70 A2:100 F#2:70 B2:90 E3:80 C3:70 A2:100 D3:70 B2:90" },

            { "Mixolydian Sus2", "Pad", "CHORD Sus2 in D Mixolydian: C, D, E, G and A make Sus2 chords inside the scale; F and B would leave it and stay silent, the header says why; hold the keys",
              { { "waveform", 3.0f }, { "attack", 0.5f }, { "decay", 0.6f }, { "sustain", 0.8f }, { "release", 1.6f },
                { "cutoff", 1800.0f }, { "filterRes", 10.0f }, { "chorusMix", 40.0f },
                { "reverbSize", 70.0f }, { "reverbMix", 30.0f },
                { "chord", 6.0f }, { "seqKey", 2.0f }, { "seqScale", 5.0f },
                { "width", 0.8f }, { "gain", -9.0f } } },

            { "Dim7 Harmonic", "Sequence", "Dim 7 CHORD STEPS in A Harmonic minor: G#, B, D and F are one diminished chord in four inversions and sound; A, C and E would leave the scale and stay silent; watch the header",
              { { "waveform", 2.0f }, { "attack", 0.004f }, { "decay", 0.3f }, { "sustain", 0.3f }, { "release", 0.3f },
                { "cutoff", 3500.0f }, { "echoMix", 20.0f },
                { "chord", 12.0f }, { "chordSteps", 1.0f }, { "seqKey", 9.0f }, { "seqScale", 8.0f },
                { "seqOn", 1.0f }, { "seqRate", 1.0f }, { "seqTempo", 100.0f }, { "seqGate", 0.7f },
                { "width", 0.6f }, { "gain", -14.0f } },
              "A2:60 G#2:100 B2:90 C3:60 D3:100 E3:60 F3:90 G#2:80 B2:100 A2:60 D3:90 E3:60 F3:100 C3:60 G#2:90 B2:80" },

            { "Whole Tone Aug", "Pad", "CHORD Aug triad triad in C Whole tone, the one scale that holds Aug triads: C, D, E, F#, G# and A# shimmer as two chords; any other key is silent and the header says it is not in C Whole tone",
              { { "waveform", 3.0f }, { "attack", 0.6f }, { "decay", 0.8f }, { "sustain", 0.8f }, { "release", 2.0f },
                { "cutoff", 2600.0f }, { "chorusRate", 0.8f }, { "chorusDepth", 60.0f }, { "chorusMix", 50.0f },
                { "echoMix", 20.0f }, { "reverbSize", 80.0f }, { "reverbMix", 35.0f },
                { "chord", 5.0f }, { "seqKey", 0.0f }, { "seqScale", 12.0f },
                { "width", 0.9f }, { "gain", -10.5f } } },

            { "Lydian Numerals", "Sequence", "CHORD Diatonic STEPS walk up F Lydian, one chord per step; watch the header name each chord with its roman numeral (I II iii iv° V vi vii) and the lit voices stay in the scale",
              { { "waveform", 2.0f }, { "attack", 0.02f }, { "decay", 0.5f }, { "sustain", 0.6f }, { "release", 0.4f },
                { "cutoff", 2400.0f }, { "chorusMix", 30.0f }, { "reverbMix", 20.0f },
                { "chord", 1.0f }, { "chordSteps", 1.0f }, { "seqKey", 5.0f }, { "seqScale", 4.0f },
                { "seqOn", 1.0f }, { "seqRate", 0.0f }, { "seqTempo", 80.0f }, { "seqGate", 0.9f }, { "seqLength", 8.0f },
                { "width", 0.7f }, { "gain", -10.0f } },
              "F2:100 G2:90 A2:90 B2:90 C3:100 D3:90 E3:90 F2:100 -C3 -C3 -C3 -C3 -C3 -C3 -C3 -C3" },

            // The Lead gap, programs 121-124 follow the five above: four leads, each teaching one control.
            { "Pulse Chorus", "Lead", "A square through a slow, deep CHORUS: the detuned copies phase against each other so the pulse seems to widen and narrow, as PWM does, while a triangle LFO moves the filter; mono, play C3 to C5",
              { { "waveform", 1.0f }, { "attack", 0.01f }, { "decay", 0.2f }, { "sustain", 0.8f }, { "release", 0.25f },
                { "cutoff", 4500.0f }, { "lfoShape", 1.0f }, { "lfoRate", 0.35f }, { "lfoCutoff", 0.8f },
                { "chorusRate", 0.4f }, { "chorusDepth", 90.0f }, { "chorusMix", 80.0f },
                { "voiceCount", 1.0f }, { "width", 0.8f }, { "gain", -2.0f } } },

            { "Touch FM Lead", "Lead", "FM at RATIO 2 that answers your touch: soft notes are a pure flute, hard ones bark (FM VEL +6, AMP VEL 70%, FILTER VEL 1); mono with a little glide, play C3 to C5 at different strengths",
              { { "waveform", 0.0f }, { "ringRatio", 2.0f }, { "fmIndex", 0.4f }, { "fmVel", 6.0f }, { "ampVel", 70.0f },
                { "attack", 0.005f }, { "decay", 0.3f }, { "sustain", 0.7f }, { "release", 0.2f },
                { "cutoff", 3500.0f }, { "filterVel", 1.0f }, { "voiceCount", 1.0f }, { "glide", 40.0f },
                { "echoMix", 15.0f }, { "width", 0.4f }, { "gain", -2.0f } } },

            { "Fold Touch", "Lead", "A triangle folded harder the harder you play (FOLD VEL +6 from a gentle DRIVE of 1.2): soft notes are mellow, hard ones grow bright ripples; play C3 to C5 at different strengths",
              { { "waveform", 2.0f }, { "foldMix", 100.0f }, { "foldDrive", 1.2f }, { "foldVel", 6.0f }, { "ampVel", 40.0f },
                { "attack", 0.005f }, { "decay", 0.3f }, { "sustain", 0.8f }, { "release", 0.25f },
                { "chorusMix", 20.0f }, { "voiceCount", 1.0f }, { "width", 0.5f }, { "gain", -0.5f } } },

            { "Glide Singer", "Lead", "A mono saw with LEGATO and a 140 ms GLIDE: overlapping notes slide like a voice; press the key after it sounds and aftertouch adds vibrato (AT VIBRATO 80%); play C3 to C5",
              { { "waveform", 3.0f }, { "attack", 0.03f }, { "decay", 0.3f }, { "sustain", 0.9f }, { "release", 0.3f },
                { "cutoff", 2800.0f }, { "filterRes", 10.0f }, { "lfoRate", 5.5f }, { "atVibrato", 80.0f },
                { "voiceCount", 1.0f }, { "legato", 1.0f }, { "glide", 140.0f },
                { "echoMix", 20.0f }, { "reverbMix", 15.0f }, { "width", 0.4f }, { "gain", -3.0f } } },

            // ── v1.18.2: twelve "limits" presets (Julian, 17 Dec 2026: push NeonSynth to its limits).
            // Each stacks as many stages as it can and still plays as music; the description names
            // the stages and what to listen for. Trimmed to the bank's level (hold RMS about -26.5 dB).
            { "Event Horizon", "Pad", "CUSTOM odd harmonics, FM at 2:1, a comb of half a period (-> DELAY, TUNE 0.5) that rings on the even harmonics and that LFO FEEDBACK swings in and out, Glass Harmonic, chorus, echo, a huge hall: listen for the even harmonics swelling every 12 s; press to open it",
              { { "custom", 1.0f }, { "fmIndex", 1.2f }, { "ringRatio", 2.0f }, { "ringMix", 15.0f },
                { "fbDelay", 70.0f }, { "fbTune", 0.5f },
                { "lfoShape", 0.0f }, { "lfoRate", 0.08f }, { "lfoFeedback", 70.0f }, { "lfoCutoff", 1.0f },
                { "cutoff", 2500.0f }, { "filterRes", 35.0f },
                { "attack", 2.5f }, { "decay", 1.0f }, { "sustain", 0.85f }, { "release", 5.0f },
                { "chord", 9.0f }, { "characterType", 2.0f }, { "characterMix", 40.0f },
                { "chorusMix", 35.0f }, { "echoSync", 1.0f }, { "echoDivision", 1.0f }, { "echoFeedback", 45.0f },
                { "echoTone", 4000.0f }, { "echoMix", 20.0f },
                { "reverbSize", 95.0f }, { "reverbDamping", 30.0f }, { "reverbMix", 45.0f },
                { "atCutoff", 1.5f }, { "atVibrato", 20.0f }, { "width", 1.0f }, { "gain", -14.5f } },
              nullptr, nullptr, "1:1 2:0.2 3:0.5 4:0.1 5:0.35 7:0.25 9:0.2 11:0.15 13:0.1 15:0.06" },

            { "Tuned Cloud Cathedral", "Pad", "A wide grain cloud given pitch by -> DELAY at 85% tuned to each note, ringed an octave up, CHORD Minor 7, Tape Slap, a long hall: the comb pulls pitch out of air; lower -> DELAY to hear the cloud dissolve",
              { { "source", 2.0f }, { "grPos", 0.3f }, { "grScan", 0.08f }, { "grSize", 220.0f }, { "grDensity", 90.0f },
                { "grSpray", 0.3f }, { "grJitter", 15.0f }, { "grSizeSpread", 70.0f }, { "grPanSpread", 100.0f },
                { "fbDelay", 85.0f }, { "fbTune", 1.0f }, { "ringRatio", 2.0f }, { "ringMix", 25.0f },
                { "chord", 10.0f }, { "characterType", 1.0f }, { "characterMix", 30.0f },
                { "lfoShape", 1.0f }, { "lfoRate", 0.05f }, { "lfoCutoff", 0.8f },
                { "cutoff", 3000.0f }, { "filterRes", 20.0f },
                { "attack", 2.0f }, { "decay", 1.0f }, { "sustain", 0.9f }, { "release", 6.0f },
                { "reverbSize", 100.0f }, { "reverbDamping", 35.0f }, { "reverbMix", 50.0f },
                { "width", 1.0f }, { "gain", -9.5f } } },

            { "Probability Acid Storm", "Sequence", "E Phrygian acid: accents fold harder (FOLD VEL) and open the filter (FILTER VEL), steps play by chance, -> FOLD and -> PITCH feedback, Bitecrusher, a ping-pong 1/8T echo: no two bars are the same",
              { { "waveform", 3.0f }, { "foldMix", 45.0f }, { "foldDrive", 2.5f }, { "foldVel", 3.0f },
                { "fbFold", 30.0f }, { "fbPitch", 8.0f }, { "fmIndex", 0.5f }, { "fmVel", 3.0f },
                { "cutoff", 450.0f }, { "filterRes", 75.0f }, { "filterDrive", 40.0f },
                { "filterEnvAmt", 3.5f }, { "filterAttack", 0.002f }, { "filterDecay", 0.18f }, { "filterSustain", 0.0f },
                { "filterVel", 2.0f },
                { "attack", 0.002f }, { "decay", 0.25f }, { "sustain", 0.6f }, { "release", 0.08f },
                { "glide", 60.0f }, { "voiceCount", 1.0f },
                { "seqOn", 1.0f }, { "seqRate", 1.0f }, { "seqSwing", 0.35f }, { "seqGate", 0.55f },
                { "seqTempo", 120.0f }, { "seqKey", 4.0f }, { "seqScale", 3.0f },
                { "characterType", 5.0f }, { "characterMix", 15.0f },
                { "echoSync", 1.0f }, { "echoDivision", 6.0f }, { "echoFeedback", 50.0f }, { "echoTone", 3000.0f },
                { "echoPingPong", 1.0f }, { "echoMix", 25.0f }, { "reverbMix", 15.0f },
                { "width", 0.5f }, { "gain", -4.8f } },
              "E2:127 E2:70?60 E3:100/ F3:90 E2:120 -E2:80 G2:80?70 E2:110~ "
              "E2:90 B2:127/ C3:85?50 E2:100 F2:127/ E2:70?60 D3:110 E2:90?80" },

            { "Inharmonic Bell Garden", "Sequence", "Fibonacci CUSTOM harmonics ringed at RATIO 2.76, between the harmonics, so whole-number partials become an inharmonic bell; CHORD Aug triad on STEPS in whole tone, steps by chance, a strike from the PITCH envelope",
              { { "custom", 1.0f }, { "ringRatio", 2.76f }, { "ringMix", 35.0f },
                { "fbDelay", 50.0f }, { "fbTune", 1.5f },
                { "pitchEnvAmount", 12.0f }, { "pitchEnvDecay", 15.0f },
                { "attack", 0.002f }, { "decay", 2.0f }, { "sustain", 0.0f }, { "release", 2.5f },
                { "cutoff", 7000.0f },
                { "chord", 5.0f }, { "chordSteps", 1.0f },
                { "seqOn", 1.0f }, { "seqRate", 3.0f }, { "seqGate", 0.3f }, { "seqTempo", 120.0f }, { "seqScale", 12.0f },
                { "characterType", 2.0f }, { "characterMix", 25.0f },
                { "echoSync", 1.0f }, { "echoDivision", 3.0f }, { "echoFeedback", 55.0f }, { "echoPingPong", 1.0f },
                { "echoMix", 30.0f }, { "reverbSize", 85.0f }, { "reverbMix", 35.0f },
                { "width", 1.0f }, { "gain", -16.5f } },
              "C4:110 D5:70?50 -E4:80 F#4:100?70 G#5:80?40 -C4:80 A#4:100 D4:70?60 "
              "E5:110?80 -E4:80 C5:90?50 G#4:100 -C4:80 F#5:70?40 D4:100?70 -C4:80",
              nullptr, "1:1 2:0.4 3:0.6 5:0.3 8:0.2 13:0.15 21:0.08" },

            { "Chaos Fold Lead", "Lead", "A folded square whose -> FOLD and -> PITCH feedback is redrawn seven times a second by a Random LFO on FEEDBACK: each moment a different amount of chaos; mono, legato glide, a pitch blip on each attack",
              { { "waveform", 1.0f }, { "foldMix", 75.0f }, { "foldDrive", 4.5f }, { "foldVel", 3.0f },
                { "fbFold", 40.0f }, { "fbPitch", -20.0f },
                { "lfoShape", 4.0f }, { "lfoRate", 7.0f }, { "lfoFeedback", 45.0f }, { "lfoCutoff", 1.0f },
                { "pitchEnvAmount", 7.0f }, { "pitchEnvDecay", 40.0f },
                { "voiceCount", 1.0f }, { "legato", 1.0f }, { "glide", 120.0f },
                { "cutoff", 2800.0f }, { "filterRes", 40.0f }, { "filterDrive", 15.0f }, { "filterEnvAmt", 1.5f },
                { "attack", 0.005f }, { "decay", 0.3f }, { "sustain", 0.8f }, { "release", 0.3f },
                { "characterType", 0.0f }, { "characterMix", 30.0f }, { "chorusMix", 30.0f },
                { "echoSync", 1.0f }, { "echoDivision", 5.0f }, { "echoFeedback", 40.0f }, { "echoMix", 25.0f },
                { "reverbMix", 25.0f }, { "atVibrato", 40.0f }, { "width", 0.5f }, { "gain", -2.4f } } },

            { "Clangor Choir", "Pad", "A CUSTOM vowel through a ring at a fixed 97 Hz (TRACK off) under CHORD Add 9: every note of the chord gets different sidebands, so the same shape clangs differently in every key; band-pass, Metallic Klang, tremolo",
              { { "custom", 1.0f }, { "ringTrack", 0.0f }, { "ringHz", 97.0f }, { "ringMix", 45.0f },
                { "chord", 13.0f }, { "filterMode", 2.0f }, { "cutoff", 2200.0f }, { "filterRes", 30.0f },
                { "lfoShape", 0.0f }, { "lfoRate", 4.0f }, { "lfoAmp", 15.0f },
                { "attack", 1.5f }, { "decay", 1.0f }, { "sustain", 0.8f }, { "release", 4.0f },
                { "characterType", 3.0f }, { "characterMix", 35.0f }, { "chorusMix", 40.0f },
                { "reverbSize", 80.0f }, { "reverbMix", 40.0f }, { "width", 0.9f }, { "gain", -3.5f } },
              nullptr, nullptr, "1:0.6 2:0.35 3:0.25 4:0.2 5:0.3 6:0.5 7:0.6 8:0.5 9:0.35 10:0.2 11:0.1 12:0.08" },

            { "Comb Nebula", "FX", "The Random source plus NOISE into -> DELAY at 96%, tuned to each note: noise becomes plucked strings, CHORD Sus4, and the PITCH envelope starts the whole comb two octaves down and lifts it to the note over three seconds, into a half-note echo and a vast hall",
              { { "source", 3.0f }, { "noiseLevel", 15.0f }, { "fbDelay", 96.0f }, { "fbTune", 1.0f },
                { "chord", 7.0f }, { "pitchEnvAmount", -24.0f }, { "pitchEnvDecay", 3000.0f },
                { "attack", 0.01f }, { "decay", 3.0f }, { "sustain", 0.6f }, { "release", 4.0f },
                { "cutoff", 6000.0f }, { "lfoShape", 0.0f }, { "lfoRate", 0.3f }, { "lfoCutoff", 0.7f },
                { "echoSync", 1.0f }, { "echoDivision", 0.0f }, { "echoFeedback", 60.0f }, { "echoMix", 30.0f },
                { "reverbSize", 90.0f }, { "reverbMix", 45.0f }, { "width", 1.0f }, { "gain", -19.6f } } },

            { "Tectonic Sub", "Bass", "A sawtooth with FM at RATIO 0.5 (a sub-harmonic), fold driven by velocity, -> FOLD feedback, a 12-semitone pitch thump, a hard filter envelope and CHARACTER Sub Octave: play soft and hard and hear the fold open",
              { { "waveform", 3.0f }, { "fmIndex", 1.5f }, { "ringRatio", 0.5f }, { "fmVel", 2.0f },
                { "foldMix", 35.0f }, { "foldDrive", 3.0f }, { "foldVel", 3.0f }, { "fbFold", 25.0f },
                { "pitchEnvAmount", 12.0f }, { "pitchEnvDecay", 30.0f },
                { "cutoff", 300.0f }, { "filterRes", 55.0f }, { "filterDrive", 50.0f },
                { "filterEnvAmt", 3.0f }, { "filterDecay", 0.25f }, { "filterSustain", 0.2f }, { "filterVel", 1.5f },
                { "attack", 0.002f }, { "decay", 0.4f }, { "sustain", 0.7f }, { "release", 0.15f },
                { "voiceCount", 1.0f }, { "legato", 1.0f }, { "glide", 40.0f },
                { "characterType", 4.0f }, { "characterMix", 50.0f }, { "width", 0.2f }, { "gain", -3.2f } } },

            { "Harmonic Minor Machine", "Sequence", "The built-in pad looped as the source, CHORD Diatonic on STEPS in A harmonic minor: Am, F, Dm and E, where the scale's G# makes E major; ringed an octave up, a comb at 40%, chorus, echo, hall. Listen for the G# in the fourth chord",
              { { "source", 1.0f }, { "smpLoop", 1.0f },
                { "chord", 1.0f }, { "chordSteps", 1.0f }, { "seqKey", 9.0f }, { "seqScale", 8.0f },
                { "seqOn", 1.0f }, { "seqRate", 0.0f }, { "seqTempo", 120.0f }, { "seqGate", 0.95f },
                { "ringRatio", 2.0f }, { "ringMix", 15.0f }, { "fbDelay", 40.0f }, { "fbTune", 1.0f },
                { "cutoff", 2500.0f }, { "filterRes", 25.0f },
                { "lfoShape", 1.0f }, { "lfoSync", 1.0f }, { "lfoDivision", 2.0f }, { "lfoCutoff", 1.0f },
                { "attack", 0.15f }, { "decay", 0.5f }, { "sustain", 0.85f }, { "release", 0.8f },
                { "glide", 80.0f }, { "chorusMix", 40.0f },
                { "echoSync", 1.0f }, { "echoDivision", 1.0f }, { "echoFeedback", 35.0f }, { "echoMix", 20.0f },
                { "reverbSize", 70.0f }, { "reverbMix", 30.0f }, { "width", 0.9f }, { "gain", -1.5f } },
              "A2:100~ A2:100~ A2:100~ A2:100 F2:100~ F2:100~ F2:100~ F2:100 "
              "D2:100~ D2:100~ D2:100~ D2:100 E2:110~ E2:110~ E2:110~ E2:110/" },

            { "Pressure Beast", "Lead", "Pressure does four jobs at once: AT CUTOFF opens the filter, AT AMP swells the level, AT VIBRATO widens the pitch, while velocity sets the FM and the feedback; hold a note and lean into the key",
              { { "waveform", 3.0f }, { "fmIndex", 0.4f }, { "ringRatio", 2.0f }, { "fmVel", 4.0f },
                { "fbPitch", 25.0f }, { "feedbackVel", 50.0f },
                { "atCutoff", 3.0f }, { "atAmp", 60.0f }, { "atVibrato", 60.0f },
                { "cutoff", 600.0f }, { "filterRes", 60.0f }, { "filterDrive", 25.0f },
                { "attack", 0.01f }, { "decay", 0.5f }, { "sustain", 0.9f }, { "release", 0.6f },
                { "vibrato", 0.0f }, { "glide", 80.0f },
                { "characterType", 0.0f }, { "characterMix", 50.0f }, { "chorusMix", 25.0f },
                { "echoSync", 1.0f }, { "echoDivision", 1.0f }, { "echoFeedback", 40.0f }, { "echoMix", 20.0f },
                { "reverbSize", 60.0f }, { "reverbMix", 25.0f }, { "width", 0.6f }, { "gain", -2.0f } } },

            { "Carved Fourier Pulse", "Sequence", "CUSTOM harmonics cut by drawn CHOP depths at COMB 3 (48 steps a cycle) inside each note, a D Dorian 1/16T line, a synced 1/8 LFO on the cutoff: three rhythms at three time scales, the cycle, the step and the bar",
              { { "custom", 1.0f }, { "chopOvertone", 120.0f }, { "chopComb", 3.0f },
                { "cutoff", 1800.0f }, { "filterRes", 45.0f }, { "filterEnvAmt", 2.0f }, { "filterDecay", 0.12f }, { "filterSustain", 0.0f },
                { "lfoShape", 3.0f }, { "lfoSync", 1.0f }, { "lfoDivision", 5.0f }, { "lfoCutoff", 1.5f },
                { "attack", 0.002f }, { "decay", 0.2f }, { "sustain", 0.4f }, { "release", 0.1f },
                { "seqOn", 1.0f }, { "seqRate", 4.0f }, { "seqGate", 0.7f }, { "seqTempo", 120.0f },
                { "seqKey", 2.0f }, { "seqScale", 2.0f },
                { "fbDelay", 35.0f }, { "fbTune", 2.0f },
                { "echoSync", 1.0f }, { "echoDivision", 6.0f }, { "echoFeedback", 45.0f }, { "echoPingPong", 1.0f }, { "echoMix", 25.0f },
                { "reverbMix", 20.0f }, { "width", 0.8f }, { "gain", -10.6f } },
              "D3:120 A3:80 F3:90 D4:100 C4:80?70 A3:90 E3:110 G3:80 "
              "D3:120 B3:80?60 A3:100 F3:90 D4:110 C4:80?70 A3:90 E3:80",
              nullptr, "1:1 2:0.5 3:0.6 4:0.2 5:0.45 6:0.1 7:0.3 9:0.2 11:0.15", "15 0 8 0 12 0 4 0 15 0 0 8 0 12 4 0" },

            { "Total Signal Path", "FX", "Every stage at once: CUSTOM, CHOP, NOISE, FOLD, RING and FM, all three feedback routes swung by LFO FEEDBACK, both envelopes, CHORD, velocity and pressure, CHARACTER, chorus, echo and reverb. Turn stages off one at a time to hear each one leave",
              { { "custom", 1.0f }, { "chopOvertone", 60.0f }, { "chopComb", 2.0f }, { "noiseLevel", 8.0f },
                { "foldMix", 40.0f }, { "foldDrive", 3.0f }, { "foldVel", 2.0f },
                { "ringRatio", 1.5f }, { "ringMix", 25.0f }, { "fmIndex", 0.7f }, { "fmVel", 2.0f },
                { "fbPitch", 20.0f }, { "fbFold", 30.0f }, { "fbDelay", 60.0f }, { "fbTune", 0.75f },
                { "lfoShape", 1.0f }, { "lfoRate", 0.15f }, { "lfoFeedback", 60.0f }, { "lfoCutoff", 1.2f }, { "lfoPitch", 0.1f },
                { "pitchEnvAmount", -5.0f }, { "pitchEnvDecay", 200.0f },
                { "cutoff", 2000.0f }, { "filterRes", 45.0f }, { "filterDrive", 30.0f },
                { "filterEnvAmt", 2.0f }, { "filterAttack", 0.5f }, { "filterDecay", 1.5f }, { "filterSustain", 0.3f },
                { "attack", 0.3f }, { "decay", 1.0f }, { "sustain", 0.75f }, { "release", 3.0f },
                { "chord", 11.0f }, { "atCutoff", 1.5f }, { "atVibrato", 30.0f },
                { "characterType", 3.0f }, { "characterMix", 30.0f }, { "chorusMix", 35.0f },
                { "echoSync", 1.0f }, { "echoDivision", 1.0f }, { "echoFeedback", 50.0f }, { "echoPingPong", 1.0f }, { "echoMix", 25.0f },
                { "reverbSize", 85.0f }, { "reverbMix", 40.0f }, { "width", 1.0f }, { "gain", -14.3f } },
              nullptr, nullptr, "1:1 2:0.3 3:0.5 4:0.15 5:0.4 6:0.1 7:0.3 8:0.1 9:0.2 11:0.15 13:0.1" },

            // ── v1.18.2: slow-motion studies (SLOW), A/B twins (A/B) and recordable sequences (Record) ──
            { "Slow Staircase", "Keys", "One held note whose cycle is cut into 16 steps by drawn CHOP depths, from none to full: turn SLOW on (RATE 2 to 4) and watch the triangle lose a little more of itself at each step, a staircase of steps in one cycle; hold C3",
              { { "waveform", 2.0f }, { "chopOvertone", 100.0f }, { "chopComb", 1.0f },
                { "cutoff", 9000.0f }, { "attack", 0.01f }, { "decay", 0.5f }, { "sustain", 0.9f }, { "release", 0.5f },
                { "reverbSize", 40.0f }, { "reverbMix", 12.0f }, { "gain", -2.9f } },
              nullptr, nullptr, nullptr, "0 2 4 6 8 10 12 14 15 13 11 9 7 5 3 1" },

            { "Slow Fold Bloom", "Lead", "A pure sine folded back on itself (FOLD 100%, DRIVE 6): turn SLOW on and watch each cycle sprout extra ripples where the wave is folded; lower FOLD DRIVE and the ripples smooth out into the sine again; hold C3",
              { { "waveform", 0.0f }, { "foldMix", 100.0f }, { "foldDrive", 6.0f },
                { "cutoff", 12000.0f }, { "attack", 0.01f }, { "decay", 0.3f }, { "sustain", 0.9f }, { "release", 0.4f },
                { "glide", 60.0f }, { "chorusMix", 15.0f }, { "reverbSize", 40.0f }, { "reverbMix", 12.0f }, { "gain", -3.5f } } },

            { "Slow Ringing Stack", "FX", "RING at 1.5, FOLD, CHOP and a resonant low-pass stacked on one sawtooth: turn SLOW on and watch the filter ring after each edge of the cycle, then the fold, the ring and the chop each reshape what it rings on; turn stages off one at a time; hold C2",
              { { "waveform", 3.0f }, { "ringRatio", 1.5f }, { "ringMix", 40.0f },
                { "foldMix", 35.0f }, { "foldDrive", 2.0f },
                { "chopOvertone", 40.0f }, { "chopComb", 2.0f },
                { "cutoff", 1400.0f }, { "filterRes", 75.0f }, { "filterDrive", 20.0f },
                { "attack", 0.02f }, { "decay", 0.5f }, { "sustain", 0.9f }, { "release", 0.8f },
                { "chorusMix", 25.0f }, { "reverbSize", 60.0f }, { "reverbMix", 20.0f }, { "width", 0.8f }, { "gain", -6.0f } } },

            { "Twin Drive Bass", "Bass", "An A/B starting point: a sawtooth through a resonant low-pass with filter DRIVE at 0. Store this as A, then in B turn only filter DRIVE up to 70%: A/B matches the loudness, so what you hear change is the growl added to the resonance; play C1 to C2",
              { { "waveform", 3.0f }, { "cutoff", 700.0f }, { "filterRes", 55.0f }, { "filterDrive", 0.0f },
                { "filterEnvAmt", 2.0f }, { "filterDecay", 0.35f }, { "filterSustain", 0.2f },
                { "attack", 0.005f }, { "decay", 0.4f }, { "sustain", 0.8f }, { "release", 0.25f },
                { "gain", -9.2f } } },

            { "Twin Character Keys", "Keys", "An A/B starting point: a plain triangle key with CHARACTER set to Glass Harmonic at MIX 0. Store this as A, then in B turn only CHARACTER MIX up to 100%: the same note gains bright glassy overtones at the same loudness; play C4 to C5",
              { { "waveform", 2.0f }, { "characterType", 2.0f }, { "characterMix", 0.0f },
                { "cutoff", 6000.0f }, { "attack", 0.003f }, { "decay", 1.2f }, { "sustain", 0.1f }, { "release", 0.6f },
                { "reverbSize", 40.0f }, { "reverbMix", 10.0f }, { "gain", -1.1f } } },

            { "Twin Chorus Pad", "Pad", "An A/B starting point: a sawtooth pad with the CHORUS set slow and deep but its MIX at 0. Store this as A, then in B turn only CHORUS MIX up to 60%: the loudness stays the same, the pad starts to move and widen; hold chords",
              { { "waveform", 3.0f }, { "cutoff", 1800.0f }, { "filterRes", 15.0f },
                { "attack", 0.6f }, { "decay", 0.8f }, { "sustain", 0.8f }, { "release", 1.5f },
                { "chorusRate", 0.4f }, { "chorusDepth", 70.0f }, { "chorusMix", 0.0f },
                { "width", 0.8f }, { "gain", -9.4f } } },

            { "Record Loop Dorian", "Sequence", "A D Dorian pluck line, one bar of 1/16 at 120 BPM that starts on load and loops every 2 s: press Record in the Standalone for four bars, then load the take as a Sample or Granular source and play it back at any pitch",
              { { "waveform", 3.0f }, { "cutoff", 1500.0f }, { "filterRes", 30.0f }, { "filterEnvAmt", 2.0f }, { "filterDecay", 0.18f }, { "filterSustain", 0.0f },
                { "attack", 0.002f }, { "decay", 0.25f }, { "sustain", 0.0f }, { "release", 0.15f },
                { "seqOn", 1.0f }, { "seqRate", 1.0f }, { "seqGate", 0.5f }, { "seqTempo", 120.0f }, { "seqKey", 2.0f }, { "seqScale", 2.0f },
                { "echoSync", 1.0f }, { "echoDivision", 5.0f }, { "echoFeedback", 35.0f }, { "echoMix", 20.0f },
                { "reverbSize", 45.0f }, { "reverbMix", 15.0f }, { "width", 0.7f }, { "gain", -7.1f } },
              "D3:110 F3:80 A3:90 C4:100 D4:90 C4:70 A3:90 F3:80 "
              "G3:110 A3:80 C4:90 D4:100 F4:90 D4:70 C4:90 A3:80" },

            { "Record Loop Stack", "Sequence", "Stacked stages on a four-second A minor pentatonic line (1/8 at 120 BPM, it starts on load): a sawtooth with FM, a ring at RATIO 2, FOLD, a comb at 30%, Tape Slap, chorus, echo and hall; press Record for one pass of the line and load the take as a Granular source for a cloud of it",
              { { "waveform", 3.0f }, { "fmIndex", 0.5f }, { "ringRatio", 2.0f }, { "ringMix", 20.0f },
                { "foldMix", 30.0f }, { "foldDrive", 2.5f }, { "fbDelay", 30.0f }, { "fbTune", 1.0f },
                { "cutoff", 2200.0f }, { "filterRes", 35.0f }, { "filterEnvAmt", 1.5f }, { "filterDecay", 0.3f }, { "filterSustain", 0.1f },
                { "attack", 0.004f }, { "decay", 0.35f }, { "sustain", 0.2f }, { "release", 0.3f },
                { "seqOn", 1.0f }, { "seqRate", 0.0f }, { "seqGate", 0.6f }, { "seqTempo", 120.0f }, { "seqKey", 9.0f }, { "seqScale", 10.0f },
                { "characterType", 1.0f }, { "characterMix", 30.0f }, { "chorusMix", 30.0f },
                { "echoSync", 1.0f }, { "echoDivision", 2.0f }, { "echoFeedback", 40.0f }, { "echoPingPong", 1.0f }, { "echoMix", 25.0f },
                { "reverbSize", 70.0f }, { "reverbMix", 30.0f }, { "width", 0.9f }, { "gain", -4.1f } },
              "A2:110 C3:80 E3:90 G3:100 A3:90 G3:70 E3:90 C3:80 "
              "D3:110 E3:80 G3:90 A3:100 C4:90 A3:70 G3:90 E3:80" },

            // ── v1.18.3: the arpeggiator. They need held keys; RUN stays off and the pattern gives the rhythm. ──
            { "Broken Chord Pad", "Pad", "ARP Up-Down over two octaves on a slow triangle pad: hold a triad such as C3 E3 G3 and listen for the chord rising and falling note by note, each one ringing under the next into the reverb; switch HOLD on to tap the keys and let go",
              { { "waveform", 2.0f }, { "arp", 3.0f }, { "arpOct", 2.0f }, { "seqRate", 0.0f }, { "seqGate", 1.0f }, { "seqTempo", 90.0f },
                { "attack", 0.25f }, { "decay", 0.8f }, { "sustain", 0.6f }, { "release", 2.0f }, { "cutoff", 2500.0f },
                { "chorusMix", 30.0f }, { "echoDivision", 4.0f }, { "echoFeedback", 35.0f }, { "echoMix", 20.0f },
                { "reverbSize", 75.0f }, { "reverbMix", 35.0f }, { "width", 0.8f }, { "gain", -8.0f } },
              "C4:100 E4:80 G4:90 E4:75 C4:100 E4:80 G4:90 E4:75 C4:100 E4:80 G4:90 E4:75 C4:100 E4:80 G4:90 E4:75" },

            { "One-Finger Min7 Arp", "Keys", "CHORD Minor 7 with ARP Up over two octaves: hold one key, such as A2, and listen for its minor seventh chord climbing in sixteenths; press another key and the same shape moves there",
              { { "waveform", 3.0f }, { "chord", 10.0f }, { "arp", 1.0f }, { "arpOct", 2.0f }, { "seqGate", 0.5f }, { "seqTempo", 112.0f },
                { "attack", 0.003f }, { "decay", 0.25f }, { "sustain", 0.2f }, { "release", 0.15f },
                { "cutoff", 1500.0f }, { "filterRes", 25.0f }, { "filterEnvAmt", 2.0f }, { "filterDecay", 0.2f }, { "filterSustain", 0.0f },
                { "echoMix", 20.0f }, { "width", 0.5f }, { "gain", -6.0f } },
              "A3:110 C4:80 E4:90 G4:70 A4:100 G4:80 E4:90 C4:70 A3:110 C4:80 E4:90 G4:70 A4:100 G4:80 E4:90 C4:70" },

            { "Sliding Acid Arp", "Bass", "ARP As played on a squelching sawtooth: hold C2, then G2, then D#2 and listen for your order, the accented steps opening the filter and the slide steps bending into the next note at GLIDE; turn CUTOFF and RES while it runs",
              { { "waveform", 3.0f }, { "arp", 5.0f }, { "seqGate", 0.45f }, { "seqTempo", 125.0f },
                { "glide", 80.0f }, { "voiceCount", 1.0f },
                { "attack", 0.003f }, { "decay", 0.3f }, { "sustain", 0.4f }, { "release", 0.08f },
                { "cutoff", 450.0f }, { "filterRes", 70.0f }, { "filterEnvAmt", 3.0f }, { "filterDecay", 0.18f }, { "filterSustain", 0.0f },
                { "filterVel", 2.0f }, { "width", 0.0f }, { "gain", -8.0f } },
              "C2:90 C2:60 G2:127 D#2:70/ C2:90 C2:60 A#1:120 G2:70/ C2:90 D#2:60 G2:127/ C2:70 C3:120 C2:60 D#2:100 G2:70/" },

            { "Random Bell Arp", "Sequence", "FM bells, ARP Random over three octaves, with steps that play by chance and a ping-pong echo: hold a triad such as C4 E4 G4 and listen for a melody that keeps changing from its three notes",
              { { "waveform", 0.0f }, { "arp", 6.0f }, { "arpOct", 3.0f }, { "seqGate", 0.4f }, { "seqTempo", 100.0f },
                { "fmIndex", 1.6f }, { "ringRatio", 3.5f },
                { "attack", 0.002f }, { "decay", 1.2f }, { "sustain", 0.0f }, { "release", 1.0f }, { "cutoff", 9000.0f },
                { "echoDivision", 4.0f }, { "echoFeedback", 45.0f }, { "echoMix", 30.0f },
                { "reverbSize", 60.0f }, { "reverbMix", 20.0f }, { "width", 0.9f }, { "gain", -8.0f } },
              "C5:110 E5:70?60 G5:90 E5:60?40 C5:100?80 E5:70?50 G5:90 E5:60?30 C5:110 E5:70?60 G5:90?70 E5:60?40 C5:100 E5:70?50 G5:80?60 E5:60?40" },

            { "Falling Glass Arp", "Keys", "CUSTOM glass harmonics with ARP Down over four octaves: hold a triad high up, such as C3 E3 G3, and listen for the chord tumbling from the top; with one key it falls in octaves",
              { { "custom", 1.0f }, { "arp", 2.0f }, { "arpOct", 4.0f }, { "seqGate", 0.5f }, { "seqTempo", 96.0f },
                { "attack", 0.002f }, { "decay", 0.9f }, { "sustain", 0.0f }, { "release", 0.8f }, { "cutoff", 11000.0f },
                { "chorusMix", 20.0f }, { "reverbSize", 70.0f }, { "reverbMix", 30.0f }, { "width", 0.8f }, { "gain", -10.0f } },
              "C5:100 G4:80 E4:90 C4:70 C5:100 G4:80 E4:90 C4:70 C5:100 G4:80 E4:90 C4:70 C5:100 G4:80 E4:90 C4:70",
              nullptr, "1:1 4:0.45 9:0.25 16:0.15" },

            { "Rolling Octave Bass", "Bass", "ARP Down-Up on a rounded square bass with ties: hold one low key, such as E2, for a driving pulse, or add its fifth and octave and listen for the line rolling down and back up",
              { { "waveform", 1.0f }, { "arp", 4.0f }, { "seqGate", 0.55f }, { "seqTempo", 118.0f },
                { "voiceCount", 1.0f }, { "legato", 1.0f }, { "glide", 25.0f },
                { "attack", 0.004f }, { "decay", 0.25f }, { "sustain", 0.55f }, { "release", 0.1f },
                { "cutoff", 650.0f }, { "filterRes", 30.0f }, { "filterDrive", 30.0f }, { "filterEnvAmt", 1.5f }, { "filterDecay", 0.12f }, { "filterSustain", 0.1f },
                { "width", 0.0f }, { "gain", -8.0f } },
              "E2:120~ E2:120 E2:70 E2:80 E2:110 E2:70 E2:90~ E2:90 E2:120 E2:70 E2:80~ E2:80 E2:110 E2:70 E2:100 E2:90" },

            { "Four-Octave Climber", "Lead", "A square lead with ARP Up over four octaves: hold one key, such as C2, and listen for it climbing octave by octave with a slide into every top note; hold a triad for a long run, and turn the mod wheel for vibrato",
              { { "waveform", 1.0f }, { "arp", 1.0f }, { "arpOct", 4.0f }, { "seqRate", 4.0f }, { "seqGate", 0.6f }, { "seqTempo", 120.0f },
                { "glide", 40.0f }, { "voiceCount", 1.0f },
                { "attack", 0.004f }, { "decay", 0.2f }, { "sustain", 0.7f }, { "release", 0.12f },
                { "cutoff", 3200.0f }, { "filterRes", 30.0f },
                { "echoDivision", 5.0f }, { "echoFeedback", 30.0f }, { "echoMix", 22.0f }, { "reverbMix", 15.0f }, { "width", 0.6f }, { "gain", -9.0f } },
              "C4:100 C4:80 C4:90/ C4:110 C4:80 C4:90 C4:80/ C4:120 C4:100 C4:80 C4:90/ C4:110 C4:80 C4:90 C4:80/ C4:120" },

            { "Fold Ladder", "Lead", "A sine whose step velocity folds it harder (FOLD VEL), ARP Down over two octaves: hold a triad and watch the SCOPE redraw a different wave on each step, plain on the soft ones and rippled on the accents",
              { { "waveform", 0.0f }, { "foldMix", 100.0f }, { "foldDrive", 2.0f }, { "foldVel", 5.0f }, { "ampVel", 20.0f },
                { "arp", 2.0f }, { "arpOct", 2.0f }, { "seqRate", 0.0f }, { "seqGate", 0.8f }, { "seqTempo", 100.0f },
                { "attack", 0.008f }, { "decay", 0.4f }, { "sustain", 0.7f }, { "release", 0.25f }, { "cutoff", 9000.0f },
                { "reverbSize", 40.0f }, { "reverbMix", 12.0f }, { "gain", -9.0f } },
              "C4:30 C4:60 C4:90 C4:127 C4:30 C4:70 C4:100 C4:127 C4:40 C4:60 C4:90 C4:127 C4:30 C4:80 C4:110 C4:127" },

            { "Tuned Tick Arp", "Percussion", "Short pitched knocks, noise and a falling sine into a comb tuned to each note, ARP Random over two octaves: hold a triad such as C3 E3 G3 and listen for a shuffled hand-drum pattern that keeps to the chord",
              { { "waveform", 0.0f }, { "noiseLevel", 25.0f }, { "arp", 6.0f }, { "arpOct", 2.0f }, { "seqGate", 0.15f }, { "seqSwing", 0.2f }, { "seqTempo", 110.0f },
                { "pitchEnvAmount", 12.0f }, { "pitchEnvDecay", 20.0f }, { "fbDelay", 55.0f },
                { "attack", 0.001f }, { "decay", 0.09f }, { "sustain", 0.0f }, { "release", 0.08f },
                { "cutoff", 4500.0f }, { "reverbSize", 30.0f }, { "reverbMix", 12.0f }, { "width", 0.9f }, { "gain", -8.0f } },
              "C3:127 C3:50 C3:80 C3:60?70 C3:110 C3:40 C3:90 C3:50?50 C3:127 C3:60 C3:80?80 C3:70 C3:100 C3:40?60 C3:90 C3:70" },

            { "Arp Cathedral", "Pad", "Limits: CHORD Add 9, ARP Up-Down over three octaves, CUSTOM harmonics, CHOP, FOLD, RING, a comb, LFO, chorus, a synced ping-pong echo and a huge reverb: hold one key and listen for a whole moving choir from one finger",
              { { "custom", 1.0f }, { "chord", 13.0f }, { "arp", 3.0f }, { "arpOct", 3.0f }, { "seqGate", 0.9f }, { "seqTempo", 110.0f },
                { "chopOvertone", 40.0f }, { "chopComb", 2.0f }, { "foldMix", 20.0f }, { "foldDrive", 2.0f },
                { "ringRatio", 2.0f }, { "ringMix", 15.0f }, { "fbDelay", 40.0f },
                { "lfoShape", 1.0f }, { "lfoRate", 0.2f }, { "lfoCutoff", 1.5f },
                { "attack", 0.08f }, { "decay", 0.6f }, { "sustain", 0.6f }, { "release", 2.5f }, { "cutoff", 2600.0f }, { "filterRes", 30.0f },
                { "chorusMix", 40.0f }, { "echoDivision", 4.0f }, { "echoFeedback", 50.0f }, { "echoMix", 30.0f },
                { "reverbSize", 90.0f }, { "reverbMix", 45.0f }, { "width", 1.0f }, { "gain", -12.0f } },
              "C4:100 C4:70 C4:85 C4:60 C4:110 C4:70 C4:85 C4:60 C4:100 C4:70 C4:85 C4:60 C4:110 C4:70 C4:90 C4:75",
              nullptr, "1:1 2:0.5 3:0.35 4:0.2 5:0.3 6:0.15 7:0.2 9:0.1" },

            { "Grain Arp Storm", "FX", "Limits: the grain cloud arpeggiated Down-Up over three octaves, with chance steps, SIZE and PAN SPREAD, a comb, LFO FEEDBACK, Metallic Klang, echo and reverb: hold a triad and listen for a storm that still follows your chord",
              { { "source", 2.0f }, { "grPos", 0.3f }, { "grScan", 0.15f }, { "grSize", 90.0f }, { "grDensity", 60.0f }, { "grSpray", 0.2f },
                { "grSizeSpread", 50.0f }, { "grPanSpread", 85.0f },
                { "arp", 4.0f }, { "arpOct", 3.0f }, { "seqRate", 3.0f }, { "seqGate", 0.8f }, { "seqTempo", 105.0f },
                { "fbDelay", 60.0f }, { "fbTune", 1.0f }, { "lfoShape", 4.0f }, { "lfoRate", 3.0f }, { "lfoCutoff", 1.0f }, { "lfoFeedback", 40.0f },
                { "attack", 0.02f }, { "decay", 0.4f }, { "sustain", 0.7f }, { "release", 1.2f }, { "cutoff", 3500.0f }, { "filterRes", 35.0f },
                { "characterType", 3.0f }, { "characterMix", 30.0f }, { "echoDivision", 6.0f }, { "echoFeedback", 50.0f }, { "echoMix", 30.0f },
                { "reverbSize", 85.0f }, { "reverbMix", 35.0f }, { "width", 1.0f }, { "gain", -10.0f } },
              "C4:110 C4:70?60 C4:90 C4:60?40 C4:100?70 C4:80 C4:90?50 C4:60 C4:120 C4:70?60 C4:90 C4:60?40 C4:100 C4:80?70 C4:90?50 C4:70" },

            { "Arp Feedback Engine", "Sequence", "Limits: ARP As played over two octaves through FM, FOLD, all three feedback routes, a pitch drop, velocity routes, Sub Octave, an LFO and a synced echo, with ties, slides and chance: hold keys one at a time, C2 G2 D#2, and listen for the engine changing on every step",
              { { "waveform", 3.0f }, { "arp", 5.0f }, { "arpOct", 2.0f }, { "seqGate", 0.6f }, { "seqTempo", 116.0f },
                { "fmIndex", 0.8f }, { "fmVel", 3.0f }, { "ringRatio", 1.5f }, { "foldMix", 30.0f }, { "foldDrive", 3.0f }, { "foldVel", 2.0f },
                { "fbPitch", 20.0f }, { "fbFold", 30.0f }, { "fbDelay", 35.0f }, { "feedbackVel", 30.0f },
                { "pitchEnvAmount", 7.0f }, { "pitchEnvDecay", 40.0f }, { "glide", 60.0f }, { "voiceCount", 1.0f },
                { "lfoShape", 1.0f }, { "lfoRate", 0.13f }, { "lfoCutoff", 1.2f }, { "lfoFeedback", 50.0f },
                { "attack", 0.003f }, { "decay", 0.35f }, { "sustain", 0.5f }, { "release", 0.15f },
                { "cutoff", 900.0f }, { "filterRes", 55.0f }, { "filterDrive", 35.0f }, { "filterEnvAmt", 2.0f }, { "filterDecay", 0.2f }, { "filterSustain", 0.1f }, { "filterVel", 1.5f },
                { "characterType", 4.0f }, { "characterMix", 30.0f }, { "echoDivision", 4.0f }, { "echoFeedback", 35.0f }, { "echoMix", 18.0f },
                { "width", 0.5f }, { "gain", -10.0f } },
              "C2:120~ C2:120 C3:70?70 G2:90/ C2:110 D#2:60?50 G2:100 C3:80/ C2:127 C2:60?60 A#1:90~ A#1:90 C3:120/ G2:70 D#2:100?80 C2:80/" },

            // v1.18.3: an acoustic-style kick and snare, played from the keys (Julian, 24 Dec).
            { "Beater Kick", "Percussion", "A sine that drops two octaves, with a flick of noise through a filter that shuts in 30 ms: an acoustic kick, beater click first and drum after; play C1 to C2, harder for more click",
              { { "waveform", 0.0f }, { "noiseLevel", 60.0f }, { "pitchEnvAmount", 26.0f }, { "pitchEnvDecay", 35.0f },
                { "attack", 0.001f }, { "decay", 0.26f }, { "sustain", 0.0f }, { "release", 0.2f },
                { "cutoff", 120.0f }, { "filterRes", 10.0f }, { "filterDrive", 45.0f }, { "filterEnvAmt", 3.5f }, { "filterVel", 3.0f },
                { "filterAttack", 0.001f }, { "filterDecay", 0.03f }, { "filterSustain", 0.0f }, { "filterRelease", 0.03f },
                { "voiceCount", 1.0f }, { "width", 0.0f }, { "gain", -1.0f } } },

            { "Tuned Snare", "Percussion", "A tuned drum and its wires: a band-pass starts on a triangle's falling note and opens onto the noise, so the drum speaks first and the rattle outlasts it; play C3 to C4 to tune it",
              { { "waveform", 2.0f }, { "noiseLevel", 65.0f }, { "pitchEnvAmount", 7.0f }, { "pitchEnvDecay", 30.0f },
                { "attack", 0.001f }, { "decay", 0.22f }, { "sustain", 0.0f }, { "release", 0.2f },
                { "filterMode", 2.0f }, { "cutoff", 3200.0f }, { "filterDrive", 25.0f }, { "filterEnvAmt", -3.0f },
                { "filterAttack", 0.001f }, { "filterDecay", 0.09f }, { "filterSustain", 0.0f }, { "filterRelease", 0.05f },
                { "reverbSize", 12.0f }, { "reverbMix", 8.0f }, { "voiceCount", 2.0f }, { "width", 0.0f }, { "gain", 6.0f } } },

            // v1.18.4: two sounds chosen for how they look in the Standalone's visualizer.
            { "Marching Ridges", "Pad", "A triangle through RING at RATIO 2.01, just off a whole number, so each cycle differs a little from the last: in the Standalone's visualizer the ridges drift diagonally, and at RATIO 2.00 they stand still; hold C2",
              { { "waveform", 2.0f }, { "ringRatio", 2.01f }, { "ringMix", 100.0f },
                { "attack", 0.4f }, { "decay", 0.5f }, { "sustain", 1.0f }, { "release", 1.5f }, { "cutoff", 3000.0f },
                { "chorusMix", 25.0f }, { "reverbSize", 60.0f }, { "reverbMix", 20.0f }, { "gain", -3.0f } } },

            { "Mountain Range", "Sequence", "A sine whose velocity sets both its level and its folds (FOLD VEL), one slow note per step: in the Standalone's visualizer each note rises as its own mountain, taller and with more peaks on the accents",
              { { "waveform", 0.0f }, { "foldMix", 100.0f }, { "foldDrive", 1.0f }, { "foldVel", 5.0f },
                { "attack", 0.06f }, { "decay", 0.42f }, { "sustain", 0.0f }, { "release", 0.3f },
                { "cutoff", 1500.0f }, { "filterRes", 20.0f }, { "filterEnvAmt", 2.5f },
                { "filterAttack", 0.001f }, { "filterDecay", 0.3f }, { "filterSustain", 0.0f },
                { "voiceCount", 1.0f }, { "seqOn", 1.0f }, { "seqRate", 0.0f }, { "seqGate", 0.9f }, { "seqTempo", 75.0f },
                { "reverbSize", 50.0f }, { "reverbMix", 15.0f }, { "gain", -3.5f } },
              "C2:127 G2:60 C3:95 G2:45 D#2:110 A#2:60 D#3:90 C3:40 "
              "C2:127 G2:60 C3:95 G2:45 D#2:110 A#2:60 D#3:90 C3:40" },
        };
        return presets;
    }
}
