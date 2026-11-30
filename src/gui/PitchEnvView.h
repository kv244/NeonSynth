// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include "gui/NeonStyle.h"

/**
    The ENVELOPE panel's PITCH tab picture (v1.15.0, the mock-up Julian approved on 30 Nov 2026):
    the pitch envelope's drop, offset(t) = AMOUNT x exp (-t ln 1000 / DECAY), from AMOUNT at the
    note's start back to 0 (the middle line) at DECAY, where it is 60 dB down.

    The time axis runs from 0 to DECAY, so the curve keeps its shape and DECAY is the number at
    its end; the height follows |AMOUNT| (at least 12 semitones, so a small drop looks small).

    Two points can be dragged, as on the AMP and FILTER tabs: the square one at the start moves
    AMOUNT (up and down), the round one at the end DECAY (left and right). Double-click a point
    to reset it.
*/
class PitchEnvView : public juce::Component,
                     public juce::SettableTooltipClient
{
public:
    enum Handle { amountHandle = 0, decayHandle, numHandles };

    PitchEnvView();

    /** The parameters the points move (pitchEnvAmount, pitchEnvDecay). Without them the view only displays. */
    void attach (juce::RangedAudioParameter* amount, juce::RangedAudioParameter* decay);

    /** amountSemitones: -48..48; decayMs: 1..5000. Repaints only when either changes. */
    void update (float amountSemitones, float decayMs);

    /** Where a point is drawn, in this component's coordinates. */
    juce::Point<float> handlePosition (int handle) const;

    /** The curve's height scale: semitones from the middle line to the plot's edge. */
    float semitoneRange() const noexcept   { return juce::jmax (minRange, std::abs (amount)); }

    void mouseMove (const juce::MouseEvent& e) override   { setHover (handleAt (e.position)); }
    void mouseExit (const juce::MouseEvent&) override     { if (dragging < 0) setHover (-1); }
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseDoubleClick (const juce::MouseEvent& e) override;
    void paint (juce::Graphics& g) override;

    static constexpr float minRange = 12.0f;
    static constexpr float decayX = 0.94f;   // where DECAY's point sits across the plot (room for its number)

private:
    static constexpr float handleSize = 13.0f;
    static constexpr float grabRadius = 14.0f;

    juce::Rectangle<float> plotArea() const   { return getLocalBounds().toFloat().reduced (10.0f, 9.0f); }
    juce::RangedAudioParameter* parameterFor (int handle) const;
    int handleAt (juce::Point<float> position) const;
    void setHover (int handle);

    std::array<juce::RangedAudioParameter*, numHandles> parameters {};
    int hover = -1, dragging = -1;
    float dragStartValue = 0.0f;
    float amount = 0.0f, decay = 100.0f;
    juce::Colour accent = neon::cyan;
};
