// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <bitset>
#include "plugin/NeonSynthProcessor.h"

/**
    FIND (v1.18.1, layout-spec.md section 7): hold notes, press FIND, and a map lights every
    key and scale on the SCALE list that has them all (C E G: C Major, F Major, G Major, C
    Lydian, C Mixolydian, ...: one chord cannot decide the key). The map is a fixed 12 x 12
    grid, rows SCALE's list, columns KEY's, so nothing jumps as notes change; it follows the
    keys held while it is open, and keeps the last set when they are let go.

    It never changes anything by itself. Clicking a lit cell sets KEY and SCALE as their menus
    do, then onPick runs (the editor refills the steps: one UNDO level), and the map closes.
    Message thread only.
*/
class ScaleFinder : public juce::TextButton
{
public:
    explicit ScaleFinder (NeonSynthProcessor& processor);

    /** After a pick has set KEY and SCALE: the editor refills the pattern (PatternRow::fillPatternWithScale). */
    std::function<void()> onPick;

    /** The pitch classes (bits 0-11) the map looks for now; 0 = none held yet (for tests). */
    int getPitchClasses() const noexcept   { return pitchClasses; }

    /** Every (key, scale) that has all of `pitchClasses`, as bits: bit (scale - 1) * 12 + key. */
    static std::bitset<144> scalesWith (int pitchClasses) noexcept;

    /** Reads the keys held now into the map's set (kept when none are held). */
    void followHeldKeys();

    /** Sets KEY and SCALE (one gesture each, as a pick from their menus), then calls onPick. */
    void pick (int key, StepSequencer::Scale scale);

    /** Opens the map (the button's click). */
    void showMap();

private:
    class Map;
    int keyIndex() const;
    int scaleIndex() const;
    NeonSynthProcessor& synthProcessor;
    int pitchClasses = 0;
    juce::String heldText;   // the notes held, spelled, for the map's header

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ScaleFinder)
};
