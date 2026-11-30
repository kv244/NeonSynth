// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/LoopView.h"
#include "gui/NeonStyle.h"
#include "gui/CrtFrame.h"

namespace
{
    // The chain, left to right, with each block's width (the layout is in the view's own units,
    // designWidth x designHeight; paint() scales it to the view's size).
    struct Block { const char* name; float width; };
    constexpr Block chain[] = { { "OSC", 44.0f }, { "CHOP", 44.0f }, { "NOISE", 44.0f }, { "FOLD", 44.0f }, { "AMP", 44.0f },
                                { "+", 22.0f }, { "DRIVE", 44.0f }, { "FILTER", 54.0f }, { "PAN", 44.0f } };
    constexpr float left = 4.0f, gap = 10.0f, tapRoom = 28.0f;   // tapRoom: between FILTER and PAN, for the tap
    constexpr float rowY = 108.0f, blockHeight = 26.0f;
    constexpr float pitchY = 40.0f, foldY = 68.0f;               // the two returns above the chain
    constexpr float delayTop = 150.0f, delayBottom = 176.0f;     // the delay line's box below it

    juce::String signedPercent (int percent)
    {
        return (percent > 0 ? "+" : "") + juce::String (percent) + "%";   // "-35%", "0%", "+60%"
    }

    /** A return's colour: from the dim hue at 0 to the full hue at 100%. */
    juce::Colour routeColour (int percent)
    {
        const float k = 0.22f + 0.78f * (float) std::abs (percent) / 100.0f;
        return neon::hot.withMultipliedBrightness (0.45f).interpolatedWith (neon::hot, juce::jlimit (0.0f, 1.0f, k));
    }

    void strokeRoute (juce::Graphics& g, const juce::Path& path, int percent)
    {
        if (percent == 0)
        {
            juce::Path dashed;
            const float dashes[] = { 5.0f, 5.0f };
            juce::PathStrokeType (1.5f).createDashedStroke (dashed, path, dashes, 2);
            g.setColour (neon::hot.withAlpha (0.35f));
            g.fillPath (dashed);
            return;
        }
        neon::strokeGlow (g, path, routeColour (percent), 1.2f + 1.6f * (float) std::abs (percent) / 100.0f);
    }

    void arrowUp (juce::Graphics& g, float x, float tipY, juce::Colour c)
    {
        juce::Path a;
        a.addTriangle (x, tipY, x - 4.0f, tipY - 7.0f, x + 4.0f, tipY - 7.0f);   // pointing down onto the block
        g.setColour (c);
        g.fillPath (a);
    }
}

LoopView::LoopView()
{
    setInterceptsMouseClicks (true, false);   // for its hint
    setTooltip ("The voice's feedback loop: the filter's output (the tap) goes back to the oscillator's phase (PITCH), "
                "to the fold's drive (FOLD) and round a delay tuned to the note into the filter (DELAY). "
                "A route lights up as its amount grows; a dashed one is off");
}

void LoopView::update (float pitch, float fold, float delay, float tune, bool sourceUsesPitchAndFold)
{
    const State now { juce::roundToInt (pitch * 100.0f), juce::roundToInt (fold * 100.0f), juce::roundToInt (delay * 100.0f),
                      juce::roundToInt (tune * 100.0f), sourceUsesPitchAndFold };
    if (now != state)
    {
        state = now;
        repaint();
    }
}

void LoopView::paint (juce::Graphics& g)
{
    namespace frame = neon::crt::frame;
    g.addTransform (juce::AffineTransform::scale ((float) getWidth() / (float) designWidth,
                                                  (float) getHeight() / (float) designHeight));

    // Where each block sits.
    std::array<juce::Rectangle<float>, std::size (chain)> boxes;
    float x = left;
    for (size_t i = 0; i < std::size (chain); ++i)
    {
        if (juce::String (chain[i].name) == "PAN")
            x += tapRoom;
        boxes[i] = { x, rowY - blockHeight * 0.5f, chain[i].width, blockHeight };
        x += chain[i].width + gap;
    }
    const auto box = [&boxes] (const char* name) -> juce::Rectangle<float>
    {
        for (size_t i = 0; i < std::size (chain); ++i)
            if (juce::String (chain[i].name) == name)
                return boxes[i];
        return {};
    };
    const float tapX = box ("FILTER").getRight() + tapRoom * 0.5f + gap * 0.5f;
    const auto forwardColour = neon::cyan.withMultipliedAlpha (0.75f);

    // The forward path, block to block, and on out of PAN.
    {
        juce::Path forward;
        for (size_t i = 0; i + 1 < std::size (chain); ++i)
        {
            forward.startNewSubPath (boxes[i].getRight(), rowY);
            forward.lineTo (boxes[i + 1].getX(), rowY);
        }
        forward.startNewSubPath (boxes.back().getRight(), rowY);
        forward.lineTo ((float) designWidth - 2.0f, rowY);
        g.setColour (forwardColour);
        g.strokePath (forward, juce::PathStrokeType (1.6f));
    }

    // The returns. PITCH and FOLD: up from the tap, left, down onto their block.
    const int pitchShown = state.usable ? state.pitch : 0, foldShown = state.usable ? state.fold : 0;
    const auto upperRoute = [&] (const char* target, float y, int percent)
    {
        const float tx = box (target).getCentreX();
        juce::Path p;
        p.startNewSubPath (tapX, rowY - 6.0f);
        p.lineTo (tapX, y);
        p.lineTo (tx, y);
        p.lineTo (tx, box (target).getY() - 7.0f);
        strokeRoute (g, p, percent);
        arrowUp (g, tx, box (target).getY() - 1.0f, percent == 0 ? neon::hot.withAlpha (0.35f) : routeColour (percent));
    };
    upperRoute ("OSC", pitchY, pitchShown);
    upperRoute ("FOLD", foldY, foldShown);

    // DELAY: down from the tap, left through the delay line's box, up into "+".
    const auto plus = box ("+");
    const juce::Rectangle<float> delayBox { plus.getRight() + 18.0f, delayTop, box ("FILTER").getRight() - plus.getRight() - 18.0f,
                                            delayBottom - delayTop };
    {
        const float midY = delayBox.getCentreY();
        juce::Path p;
        p.startNewSubPath (tapX, rowY + 6.0f);
        p.lineTo (tapX, midY);
        p.lineTo (delayBox.getRight(), midY);
        p.startNewSubPath (delayBox.getX(), midY);
        p.lineTo (plus.getCentreX(), midY);
        p.lineTo (plus.getCentreX(), plus.getBottom() + 7.0f);
        strokeRoute (g, p, state.delay);
        juce::Path tip;
        tip.addTriangle (plus.getCentreX(), plus.getBottom() + 1.0f, plus.getCentreX() - 4.0f, plus.getBottom() + 8.0f,
                         plus.getCentreX() + 4.0f, plus.getBottom() + 8.0f);
        g.setColour (state.delay == 0 ? neon::hot.withAlpha (0.35f) : routeColour (state.delay));
        g.fillPath (tip);
    }

    // The blocks over the lines. OSC and FOLD are where PITCH and FOLD land, "+" where DELAY does.
    for (size_t i = 0; i < std::size (chain); ++i)
    {
        const juce::String name (chain[i].name);
        const bool target = (name == "OSC" && pitchShown != 0) || (name == "FOLD" && foldShown != 0) || (name == "+" && state.delay != 0);
        const auto colour = target ? neon::hot : neon::cyan.withMultipliedAlpha (0.8f);
        g.setColour (neon::crt::screenCentre);
        g.fillRoundedRectangle (boxes[i], 3.0f);
        g.setColour (colour);
        g.drawRoundedRectangle (boxes[i], 3.0f, 1.4f);
        neon::crt::drawGlowText (g, name, boxes[i], frame::lit (colour), neon::font (11.0f, true), juce::Justification::centred, 0.2f);
    }
    g.setColour (neon::crt::screenCentre);
    g.fillRoundedRectangle (delayBox, 3.0f);
    g.setColour (state.delay == 0 ? neon::hot.withAlpha (0.35f) : routeColour (state.delay));
    g.drawRoundedRectangle (delayBox, 3.0f, 1.6f);
    neon::crt::drawGlowText (g, juce::String ((float) state.tune / 100.0f, 2) + juce::String (juce::CharPointer_UTF8 (" \xc3\x97 period")),
                             delayBox, frame::lit (neon::hot), neon::font (11.0f, true), juce::Justification::centred, 0.2f);
    neon::drawPhosphorDot (g, { tapX, rowY }, neon::hot, 5.0f);

    // What each return is doing, in words.
    const auto words = [&g] (const juce::String& text, juce::Rectangle<float> area, juce::Colour colour)
    {
        neon::crt::drawGlowText (g, text, area, colour, neon::font (11.0f), juce::Justification::centredLeft, 0.15f);
    };
    const auto dim = neon::hot.withAlpha (0.55f);
    words ("PITCH  " + (state.usable ? signedPercent (state.pitch) : juce::String ("(Oscillator, Random)")) + "   the oscillator's phase",
           { box ("OSC").getCentreX() + 8.0f, pitchY - 16.0f, 360.0f, 13.0f }, pitchShown != 0 ? frame::lit (neon::hot) : dim);
    words ("FOLD  " + (state.usable ? signedPercent (state.fold) : juce::String ("(Oscillator, Random)")) + "   the fold's drive",
           { box ("FOLD").getCentreX() + 8.0f, foldY - 16.0f, 280.0f, 13.0f }, foldShown != 0 ? frame::lit (neon::hot) : dim);
    words ("DELAY  " + signedPercent (state.delay) + "   a comb tuned to the note",
           { delayBox.getX(), delayBottom + 6.0f, 320.0f, 13.0f }, state.delay != 0 ? frame::lit (neon::hot) : dim);
    neon::crt::frame::drawHint (g, "tap", { tapX + 6.0f, rowY - 22.0f, 40.0f, 12.0f });
}
