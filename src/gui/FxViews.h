// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>

/**
    The FX page's three pictures (the mock-up Julian approved on 30 Nov 2026), one in
    each panel above its knobs. Each reads nothing itself: the page calls update() from its
    30 Hz refresh, and a view repaints only when something it shows has changed.

    ChorusView: the two copies' delays over four seconds, left solid and right dashed, swinging
                between 5 and 25 ms around 15 ms (RATE sets how fast, DEPTH how far); they move
                90 degrees apart, which is what widens the sound.
    EchoView:   the repeats, as they fade: the dry sound at the left edge, then one bar per
                repeat on a 48 dB scale, each FEEDBACK times the last and a little darker for
                TONE; left repeats point up, right ones down, alternating with PING-PONG.
    ReverbView: the decay in dB over three seconds: the lows solid, falling 60 dB in T60 (SIZE:
                0.4 s to 6 s), the highs dashed and drawn sooner for DAMPING. The highs' rule is a
                sketch, (1 + 4 x DAMPING) shorter, not the filter's exact response.
*/
class FxView : public juce::Component,
               public juce::SettableTooltipClient
{
public:
    FxView()   { setInterceptsMouseClicks (true, false); }   // for its hint

protected:
    /** The plot inside the view's frame. */
    juce::Rectangle<float> plotArea() const   { return getLocalBounds().toFloat().reduced (8.0f, 7.0f); }
    void paintFrame (juce::Graphics& g, juce::Colour colour) const;
};

class ChorusView : public FxView
{
public:
    ChorusView();
    /** rateHz: CHORUS RATE; depth, mix: 0..1. */
    void update (float rateHz, float depth, float mix);
    void paint (juce::Graphics& g) override;

    static constexpr float shownSeconds = 4.0f;

private:
    float rate = 0.6f, depth = 0.5f, mix = 0.0f;
};

class EchoView : public FxView
{
public:
    EchoView();
    /** delayMs: the echo's time now; feedback, mix: 0..1; toneHz: the loop's low-pass. */
    void update (float delayMs, float feedback, float toneHz, bool pingPong, float mix);
    void paint (juce::Graphics& g) override;

    static constexpr int shownRepeats = 9;
    static constexpr float rangeDb = 48.0f;

    /** A repeat's level in dB against the first: FEEDBACK^(k - 1), and TONE's one-pole once per
        pass at toneReferenceHz (where the ear hears an echo darken). k counts from 1. */
    static float repeatDb (int k, float feedback, float toneHz) noexcept;
    static constexpr float toneReferenceHz = 3000.0f;

private:
    float delay = 375.0f, feedback = 0.35f, tone = 6000.0f, mix = 0.0f;
    bool  pingPong = true;
};

class ReverbView : public FxView
{
public:
    ReverbView();
    /** size, damping: REVERB SIZE and DAMPING, 0..1. */
    void update (float size, float damping);
    void paint (juce::Graphics& g) override;

    static constexpr float shownSeconds = 3.0f;

private:
    float size = 0.5f, damping = 0.4f;
};
