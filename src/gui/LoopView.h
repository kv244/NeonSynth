// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>

/**
    The FEEDBACK page's live picture of the voice's loop (v1.14.0, the mock-up Julian approved
    on 29 Nov 2026): the voice's chain left to right, OSC -> CHOP -> NOISE -> FOLD -> AMP -> + ->
    DRIVE -> FILTER -> tap -> PAN, and the three returns from the tap: PITCH back to the
    oscillator and FOLD back to the fold above the chain, DELAY below it, through a box showing
    TUNE x the note's period, into the "+" after the amp envelope.

    Each return is lit by its amount (brighter as it grows) and dashed while it is 0, so the
    picture shows at a glance which routes are working. PITCH and FOLD act on the Oscillator and
    Random sources only; on Sample and Granular they are drawn dashed and dim whatever their
    amount, with the reason in the hint under the picture.

    It reads nothing itself: the page calls update() from its 30 Hz refresh, and it repaints only
    when something it shows has changed.
*/
class LoopView : public juce::Component,
                 public juce::SettableTooltipClient
{
public:
    LoopView();

    /** pitch, fold, delay: the routes' amounts, -1..1 (the parameters / 100); tune: x the period;
        sourceUsesPitchAndFold: false on Sample and Granular. */
    void update (float pitch, float fold, float delay, float tune, bool sourceUsesPitchAndFold);

    void paint (juce::Graphics& g) override;

    /** The design size the page gives it (it scales with the editor like everything else). */
    static constexpr int designWidth = 522, designHeight = 228;

private:
    struct State
    {
        int pitch = 0, fold = 0, delay = 0;   // whole percent, so a hair of movement does not repaint
        int tune = 100;                       // hundredths
        bool usable = true;
        bool operator!= (const State& o) const noexcept
        {
            return pitch != o.pitch || fold != o.fold || delay != o.delay || tune != o.tune || usable != o.usable;
        }
    };
    State state;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LoopView)
};
