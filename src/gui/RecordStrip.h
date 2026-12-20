// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>

/**
    v1.18.2 Record what you play (Standalone): the strip over the logo, (20, 24, 204, 36) on the
    design grid (layout spec 1.2, rec-strip.png). Shown only while the recorder is not idle:

      armed      hollow dot blinking at 1 Hz, "REC  play to start", the meter live, [STOP]
      recording  filled dot pulsing, "0:42 left" (amber from 0:10), meter, progress, [STOP]
      tail       as recording, "release tail"; [STOP] cuts the tail
      take       still dot, "0:42 taken", meter dim (the Save dialog is open)
      saving     as take, "saving..."
      saved      "SAVED 0:42 take", [SHOW] reveals the WAV (6 s, then hidden)
      failed     "NOT SAVED disk full" in amber (6 s); the tooltip has the path and the reason

    A view only: RecordControls sets its state and levels on the editor's timer. It never takes
    the keyboard (playing on the computer keys is never interrupted).
*/
class RecordStrip : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum class State { hidden, armed, recording, tail, take, saving, saved, failed };

    /** The strip's rects, local to its bounds (the spec's design rects less (20, 24)). */
    static constexpr int designX = 20, designY = 24, width = 204, height = 36;
    static juce::Rectangle<int> buttonArea()   { return { 156, 6, 44, 24 }; }

    RecordStrip();

    /** state, seconds used of the 1:00 limit (or the take's length), and the text for saved/failed. */
    void show (State s, double secondsUsed, double maxSeconds, const juce::String& detail = {}, const juce::String& failTooltip = {});

    /** The output's peaks this tick (linear), for the meter; it falls back slowly. */
    void setLevels (float peakLeft, float peakRight);

    State getState() const noexcept           { return state; }
    juce::String getStatusText() const;       // the time / status line as drawn
    float getMeterDb (int channel) const noexcept   { return channel == 0 ? meterDb[0] : meterDb[1]; }

    juce::TextButton button { "STOP" };        // [STOP] while armed, recording or in the tail; [SHOW] after a save

    void paint (juce::Graphics& g) override;
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

    static constexpr float meterFloorDb = -60.0f;
    static constexpr int meterBlocks = 32;

private:
    void updateButton();
    void updateText();

    State state = State::hidden;
    double used = 0.0, limit = 60.0;
    juce::String detailText;
    int shownSecond = -1;   // the accessibility description changes once a second, not per frame
    State describedState = State::hidden;
    float meterDb[2] { meterFloorDb, meterFloorDb };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RecordStrip)
};
