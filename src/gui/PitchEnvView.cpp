// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/PitchEnvView.h"
#include "gui/CrtFrame.h"
#include "dsp/PitchEnvelope.h"

namespace
{
    juce::String semitones (float st)
    {
        const auto rounded = std::round (st * 10.0f) / 10.0f;
        const bool whole = std::abs (rounded - std::round (rounded)) < 0.05f;
        return (rounded > 0.0f ? "+" : "") + juce::String (rounded, whole ? 0 : 1) + " st";
    }
}

PitchEnvView::PitchEnvView()
{
    setTooltip ("The pitch envelope: each note starts AMOUNT away from its pitch and falls back to it over DECAY. "
                "Drag the square point up or down for AMOUNT, the round one left or right for DECAY; double-click a point to reset it.");
}

void PitchEnvView::attach (juce::RangedAudioParameter* amountParameter, juce::RangedAudioParameter* decayParameter)
{
    parameters = { amountParameter, decayParameter };
}

void PitchEnvView::update (float amountSemitones, float decayMs)
{
    if (amountSemitones != amount || decayMs != decay)
    {
        amount = amountSemitones;
        decay = decayMs;
        repaint();
    }
}

juce::Point<float> PitchEnvView::handlePosition (int handle) const
{
    const auto area = plotArea();
    const float mid = area.getCentreY(), half = area.getHeight() * 0.5f;
    if (handle == amountHandle)
        return { area.getX(), mid - half * amount / semitoneRange() };
    return { area.getX() + area.getWidth() * decayX, mid };
}

void PitchEnvView::mouseDown (const juce::MouseEvent& e)
{
    dragging = handleAt (e.position);
    if (auto* param = parameterFor (dragging))
    {
        setHover (dragging);
        dragStartValue = param->getValue();
        param->beginChangeGesture();
    }
    else
    {
        dragging = -1;
    }
}

void PitchEnvView::mouseDrag (const juce::MouseEvent& e)
{
    auto* param = parameterFor (dragging);
    if (param == nullptr)
        return;
    // Both move by the distance dragged: the view's full height sweeps AMOUNT's whole range,
    // its full width DECAY's (as the AMP and FILTER tabs' times).
    const auto area = plotArea();
    const float value = dragging == amountHandle
                      ? dragStartValue - (e.position.y - e.mouseDownPosition.y) / area.getHeight()
                      : dragStartValue + (e.position.x - e.mouseDownPosition.x) / area.getWidth();
    param->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, value));
}

void PitchEnvView::mouseUp (const juce::MouseEvent& e)
{
    if (auto* param = parameterFor (dragging))
        param->endChangeGesture();
    dragging = -1;
    setHover (handleAt (e.position));
}

void PitchEnvView::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (auto* param = parameterFor (handleAt (e.position)))
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->getDefaultValue());
        param->endChangeGesture();
    }
}

void PitchEnvView::paint (juce::Graphics& g)
{
    neon::drawPanel (g, getLocalBounds().toFloat(), accent);
    const auto area = plotArea();
    const float mid = area.getCentreY(), half = area.getHeight() * 0.5f;
    const float endX = area.getX() + area.getWidth() * decayX;

    // The note's own pitch (0 st), and DECAY's place, dotted like a graticule's.
    g.setColour (accent.withAlpha (0.25f));
    g.fillRect (juce::Rectangle<float> (area.getX(), std::round (mid), area.getWidth(), 1.0f));
    g.setColour (accent.withAlpha (0.18f));
    for (float y = area.getY(); y < area.getBottom(); y += 4.0f)
        g.fillRect (juce::Rectangle<float> (std::round (endX), y, 1.0f, 2.0f));

    // The curve: AMOUNT x exp (-ln 1000 x t / DECAY), t from 0 to DECAY across 0..decayX, then flat.
    juce::Path curve;
    const int steps = juce::jmax (8, juce::roundToInt (endX - area.getX()));
    const auto k = (float) std::log (PitchEnvelope::decayRange);
    for (int i = 0; i <= steps; ++i)
    {
        const float t = (float) i / (float) steps;
        const juce::Point<float> p { area.getX() + (endX - area.getX()) * t, mid - half * amount * std::exp (-k * t) / semitoneRange() };
        if (i == 0) curve.startNewSubPath (p); else curve.lineTo (p);
    }
    curve.lineTo (area.getRight(), mid);
    auto fill = curve;
    fill.lineTo (area.getRight(), mid);
    fill.lineTo (area.getX(), mid);
    fill.closeSubPath();
    g.setColour (accent.withAlpha (amount != 0.0f ? 0.08f : 0.0f));
    g.fillPath (fill);
    neon::strokeGlow (g, curve, amount != 0.0f ? accent : accent.withAlpha (0.45f), 1.3f);

    // The points: square for AMOUNT (up / down), round for DECAY (left / right), as on AMP and FILTER.
    for (int i = 0; i < numHandles; ++i)
    {
        const auto p = handlePosition (i);
        const bool active = i == hover || i == dragging;
        const auto box = juce::Rectangle<float> (handleSize, handleSize).withCentre (p);
        const auto paintShape = [&g, i] (juce::Rectangle<float> r, float stroke)
        {
            if (i == amountHandle) { if (stroke > 0.0f) g.drawRect (r, stroke); else g.fillRect (r); }
            else                   { if (stroke > 0.0f) g.drawEllipse (r, stroke); else g.fillEllipse (r); }
        };
        g.setColour (accent.withAlpha (active ? 0.35f : 0.18f));
        paintShape (box.expanded (2.5f), 0.0f);
        g.setColour (active ? neon::phosphorOf (accent) : neon::displayInset);
        paintShape (box, 0.0f);
        g.setColour (accent);
        paintShape (box.reduced (0.75f), 1.5f);
    }

    // The values beside their points: AMOUNT right of its square, DECAY under (or over) its circle.
    const auto a = handlePosition (amountHandle), d = handlePosition (decayHandle);
    const float textY = a.y - area.getY() < 14.0f ? a.y - 1.0f : a.y - 14.0f;
    neon::crt::drawGlowText (g, semitones (amount), { a.x + 12.0f, juce::jlimit (area.getY(), area.getBottom() - 14.0f, textY), 90.0f, 14.0f },
                             neon::phosphorOf (accent).withAlpha (0.85f), neon::font (12.0f), juce::Justification::centredLeft, 0.25f);
    neon::crt::drawGlowText (g, neon::formatTime (decay * 0.001f),
                             { d.x - 80.0f, amount >= 0.0f ? d.y + 9.0f : d.y - 23.0f, 76.0f, 14.0f },
                             neon::phosphorOf (accent).withAlpha (0.85f), neon::font (12.0f), juce::Justification::centredRight, 0.25f);
}

juce::RangedAudioParameter* PitchEnvView::parameterFor (int handle) const
{
    return handle >= 0 && handle < numHandles ? parameters[(size_t) handle] : nullptr;
}

int PitchEnvView::handleAt (juce::Point<float> position) const
{
    int nearest = -1;
    float best = grabRadius;
    for (int i = 0; i < numHandles; ++i)
        if (const float d = handlePosition (i).getDistanceFrom (position); d <= best && parameters[(size_t) i] != nullptr)
        {
            best = d;
            nearest = i;
        }
    return nearest;
}

void PitchEnvView::setHover (int handle)
{
    if (std::exchange (hover, handle) != handle)
    {
        setMouseCursor (handle < 0 ? juce::MouseCursor::NormalCursor
                      : handle == amountHandle ? juce::MouseCursor::UpDownResizeCursor
                      :                          juce::MouseCursor::LeftRightResizeCursor);
        repaint();
    }
}
