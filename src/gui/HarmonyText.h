// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <vector>
#include "plugin/MidiRouter.h"

/**
    The header line's words (v1.18.2, layout-spec.md section 3), as coloured segments that
    ChordReadout paints left to right. Pure: everything it needs comes in, so the tests build
    lines without an editor.

    - CHORD on: the chord it plays ("Cmaj7: C3 E3 G3 B3", VOICES' dropped notes in amber), its
      place in the scale when SCALE is on ("   V7 in C Major"), or, when SCALE kept it silent,
      why ("D: D3 F#3 A3   Major triad not in C Major: silent", in amber).
    - CHORD Off: the chord the hand holds ("Am7/C: C3 E3 G3 A3   vi7 in C Major"), the notes
      outside SCALE in amber, or the notes alone when they make no chord.
    Names are spelled for KEY and SCALE (Harmony::spell).
*/
namespace HarmonyText
{
    struct Segment
    {
        juce::String text;
        juce::Colour colour;
        bool bold = false;
        float glow = 0.0f;   ///< drawGlowText's halo, 0 = plain text
        bool operator== (const Segment& other) const noexcept
        {
            return text == other.text && colour == other.colour && bold == other.bold && juce::exactlyEqual (glow, other.glow);
        }
    };
    using Line = std::vector<Segment>;

    struct Inputs
    {
        MidiRouter::ChordShown chord;          ///< the chord CHORD plays (type Off: none)
        Chord::Type chordSetting = Chord::Type::off;   ///< the CHORD menu now
        std::array<int, 16> held {};           ///< the keys held, bottom up (CHORD Off names them)
        int numHeld = 0;
        int key = 0;
        StepSequencer::Scale scale = StepSequencer::Scale::off;
        int voiceLimit = 16;                   ///< VOICES, for the dropped notes' note
    };

    /** The line for these inputs; empty when there is nothing to name. */
    Line build (const Inputs& in);

    /** Why CHORD and SCALE keep a step silent, for the step grid's hint (v1.18.3): "Silent: Dm7
        has F and C, which are not in D Major. ..." and what to set to hear it. */
    juce::String silentStepHint (Chord::Type type, int note, int key, StepSequencer::Scale scale);

    /** The line as plain text (tests, accessibility). */
    juce::String plainText (const Line& line);
}
