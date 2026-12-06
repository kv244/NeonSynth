// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/FxViews.h"
#include "gui/NeonStyle.h"
#include "gui/CrtFrame.h"
#include "dsp/Chorus.h"
#include "dsp/Reverb.h"

void FxView::paintFrame (juce::Graphics& g, juce::Colour colour) const
{
    const auto bounds = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (neon::crt::screenCentre);
    g.fillRoundedRectangle (bounds, 3.0f);
    g.setColour (colour.withAlpha (0.45f));
    g.drawRoundedRectangle (bounds, 3.0f, 1.0f);
}

//==============================================================================
ChorusView::ChorusView()
{
    setTooltip ("The chorus's two copies over four seconds: left solid, right dashed. Each is the sound delayed by "
                "5 to 25 ms; RATE sets how fast the delay swings, DEPTH how far. The two swing 90 degrees apart, "
                "which is what makes the sound wider");
}

void ChorusView::update (float rateHz, float newDepth, float newMix)
{
    // Rounded to what the picture can show, so a gliding knob repaints only when it moves a pixel.
    const float r = std::round (rateHz * 100.0f) / 100.0f, d = std::round (newDepth * 100.0f) / 100.0f;
    const float m = newMix > 0.0f ? 1.0f : 0.0f;
    if (r != rate || d != depth || m != mix)
    {
        rate = r; depth = d; mix = m;
        repaint();
    }
}

void ChorusView::paint (juce::Graphics& g)
{
    paintFrame (g, neon::violet);
    const auto area = plotArea();
    const float lo = (float) Chorus::minDelaySeconds, hi = (float) Chorus::maxDelaySeconds;
    const auto yOf = [&] (double seconds) { return area.getBottom() - area.getHeight() * (float) ((seconds - lo) / (hi - lo)); };

    // The centre line (15 ms).
    g.setColour (neon::violet.withAlpha (0.18f));
    g.fillRect (juce::Rectangle<float> (area.getX(), std::round (yOf (Chorus::centreDelaySeconds)), area.getWidth(), 1.0f));

    const auto colour = mix > 0.0f ? neon::violet : neon::violet.withAlpha (0.45f);
    for (int side = 0; side < 2; ++side)
    {
        juce::Path p;
        const int steps = juce::jmax (2, (int) area.getWidth());
        for (int i = 0; i <= steps; ++i)
        {
            const double t = (double) ChorusView::shownSeconds * (double) i / (double) steps;
            const double phase = juce::MathConstants<double>::twoPi * rate * t;
            const double swing = side == 0 ? std::sin (phase) : std::cos (phase);
            const juce::Point<float> pt { area.getX() + area.getWidth() * (float) i / (float) steps,
                                          yOf (Chorus::centreDelaySeconds + depth * Chorus::sweepSeconds * swing) };
            if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
        }
        if (side == 0)
        {
            neon::strokeGlow (g, p, colour, 1.4f);
        }
        else
        {
            juce::Path dashed;
            const float dashes[] = { 4.0f, 4.0f };
            juce::PathStrokeType (1.2f).createDashedStroke (dashed, p, dashes, 2);
            g.setColour (colour.withMultipliedAlpha (0.8f));
            g.fillPath (dashed);
        }
    }
    neon::crt::frame::drawHint (g, "L", { area.getX() + 2.0f, area.getY(), 12.0f, 12.0f });
}

//==============================================================================
EchoView::EchoView()
{
    setTooltip ("The echo's repeats as they fade, on a 48 dB scale: the dry sound at the left edge, then each repeat "
                "FEEDBACK times the one before and darker for TONE. Repeats on the left point up, on the right down; "
                "with PING-PONG they take turns");
}

float EchoView::repeatDb (int k, float feedback, float toneHz) noexcept
{
    const float fb = juce::jmax (1.0e-6f, feedback);
    const float ratio = toneReferenceHz / juce::jmax (1.0f, toneHz);
    const float toneDb = -10.0f * std::log10 (1.0f + ratio * ratio);   // one pass through the one-pole low-pass
    return (float) (k - 1) * 20.0f * std::log10 (fb) + (float) k * toneDb;
}

void EchoView::update (float delayMs, float newFeedback, float toneHz, bool newPingPong, float newMix)
{
    const float d = std::round (delayMs), f = std::round (newFeedback * 100.0f) / 100.0f, t = std::round (toneHz / 50.0f) * 50.0f;
    const float m = newMix > 0.0f ? 1.0f : 0.0f;
    if (d != delay || f != feedback || t != tone || newPingPong != pingPong || m != mix)
    {
        delay = d; feedback = f; tone = t; pingPong = newPingPong; mix = m;
        repaint();
    }
}

void EchoView::paint (juce::Graphics& g)
{
    paintFrame (g, neon::violet);
    const auto area = plotArea();
    const float mid = std::round (area.getCentreY());
    const float half = area.getHeight() * 0.5f - 2.0f;
    const auto colour = mix > 0.0f ? neon::violet : neon::violet.withAlpha (0.45f);

    g.setColour (neon::violet.withAlpha (0.18f));
    g.fillRect (juce::Rectangle<float> (area.getX(), mid, area.getWidth(), 1.0f));   // the time axis

    const float step = area.getWidth() / (float) (shownRepeats + 1);
    // The dry sound, both sides.
    g.setColour (neon::violet.withAlpha (0.35f));
    g.fillRect (juce::Rectangle<float> (area.getX() + 2.0f, mid - half, 1.5f, 2.0f * half));

    for (int k = 1; k <= shownRepeats; ++k)
    {
        const float db = repeatDb (k, feedback, tone);
        const float h = half * juce::jlimit (0.0f, 1.0f, 1.0f + db / rangeDb);
        if (h <= 0.5f)
            break;
        const float x = std::round (area.getX() + step * (float) k);
        const bool left = ! pingPong || k % 2 == 1, right = ! pingPong || k % 2 == 0;
        juce::Path bar;
        if (left)  { bar.startNewSubPath (x, mid); bar.lineTo (x, mid - h); }
        if (right) { bar.startNewSubPath (x, mid); bar.lineTo (x, mid + h); }
        neon::strokeGlow (g, bar, colour.withMultipliedAlpha (juce::jmap (h / half, 0.45f, 1.0f)), 1.8f);
    }
    neon::crt::frame::drawHint (g, "L", { area.getX() + 6.0f, area.getY(), 12.0f, 12.0f });
    neon::crt::frame::drawHint (g, "R", { area.getX() + 6.0f, area.getBottom() - 12.0f, 12.0f, 12.0f });
}

//==============================================================================
ReverbView::ReverbView()
{
    setTooltip ("The reverb's decay: how fast the room dies away, lows solid, highs dashed. "
                "SIZE sets the decay time, DAMPING shortens the highs");
}

void ReverbView::update (float newSize, float newDamping)
{
    // Rounded to what the picture can show, so a gliding knob repaints only when it moves a pixel.
    const float s = std::round (newSize * 100.0f) / 100.0f, d = std::round (newDamping * 100.0f) / 100.0f;
    if (s != size || d != damping)
    {
        size = s;
        damping = d;
        repaint();
    }
}

void ReverbView::paint (juce::Graphics& g)
{
    paintFrame (g, neon::violet);
    const auto area = plotArea();
    const float top = area.getY() + 2.0f, bottom = area.getBottom() - 2.0f;

    // The decay in dB against time: 60 dB falls in T60 (FdnReverb::decaySeconds), so the level
    // is a straight line down the plot's height over T60. The highs are drawn sooner, by the
    // sketch's own rule, 1 + 4 x DAMPING times shorter.
    const double t60 = FdnReverb::decaySeconds (size);
    const double highT60 = t60 / (1.0 + 4.0 * (double) damping);
    const auto line = [&] (double seconds)
    {
        juce::Path p;
        const float x0 = area.getX(), w = area.getWidth();
        const double at = juce::jmin (seconds, (double) shownSeconds);
        p.startNewSubPath (x0, top);
        if (seconds >= shownSeconds)
        {
            p.lineTo (area.getRight(), top + (bottom - top) * (float) (shownSeconds / seconds));   // not yet at the floor
        }
        else
        {
            p.lineTo (x0 + w * (float) (at / shownSeconds), bottom);                               // reaches the floor at T
            p.lineTo (area.getRight(), bottom);
        }
        return p;
    };
    neon::strokeGlow (g, line (t60), neon::violet, 1.3f);
    juce::Path dashed;
    const float dashes[] = { 4.0f, 4.0f };
    juce::PathStrokeType (1.2f).createDashedStroke (dashed, line (highT60), dashes, 2);
    g.setColour (neon::violet.withAlpha (0.8f));
    g.fillPath (dashed);
}
