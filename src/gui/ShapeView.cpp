// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/ShapeView.h"
#include "dsp/Oscillator.h"   // the Random source's levels and the waveforms it draws
#include "dsp/Sculpt.h"       // the fold it draws

ShapeView::ShapeView (NeonSynthProcessor& p, juce::AudioProcessorValueTreeState& state)
    : processor (p)
{
    sourceValue   = state.getRawParameterValue ("source");
    waveformValue = state.getRawParameterValue ("waveform");
    overtoneValue = state.getRawParameterValue ("chopOvertone");
    combValue     = state.getRawParameterValue ("chopComb");
    driveValue    = state.getRawParameterValue ("foldDrive");
    foldMixValue  = state.getRawParameterValue ("foldMix");

    customValue    = state.getRawParameterValue ("custom");
    harmonicsValue = state.getRawParameterValue ("harmonics");

    RandomStepOscillator example;   // a fixed set of levels for when no Random voice sounds
    example.reseed (1);
    exampleLevels = example.getLevels();

    setTooltip (chopTooltip);
    refresh();   // reads CUSTOM's spectrum before the first paint
}

ShapeView::~ShapeView()
{
    processor.setHeardCycleWanted (NeonSynthProcessor::HeardWish::shape, false);
}

void ShapeView::visibilityChanged()
{
    processor.setHeardCycleWanted (NeonSynthProcessor::HeardWish::shape, isVisible());
}

void ShapeView::setDrawMode (bool on)
{
    if (std::exchange (drawMode, on) != on)
    {
        refresh();
        repaint();   // the caption, even when nothing else changed
    }
}

bool ShapeView::isDrawing() const noexcept
{
    return drawMode && customValue->load() >= 0.5f
        && juce::roundToInt (sourceValue->load()) != (int) VoiceInfo::Source::random;
}

void ShapeView::refresh()
{
    HeardCycle::Frame frame;
    refresh (processor.readHeardCycle (frame) ? &frame : nullptr);
}

void ShapeView::refresh (const HeardCycle::Frame* heard)
{
    Shown now;
    now.random   = juce::roundToInt (sourceValue->load()) == (int) VoiceInfo::Source::random;
    now.waveform = juce::roundToInt (waveformValue->load());
    now.overtone = overtoneValue->load() * 0.01f;
    now.comb     = juce::jlimit (1, ChopSettings::maxComb, juce::roundToInt (combValue->load()));
    now.drive    = driveValue->load();
    now.foldMix  = foldMixValue->load() * 0.01f;
    now.depths   = processor.getChopDepths();
    now.levels   = exampleLevels;
    now.custom    = customValue->load() >= 0.5f;
    now.harmonics = juce::jlimit (1, HarmonicSpectrum::numHarmonics, juce::roundToInt (harmonicsValue->load()));
    now.fourierVersion = processor.getFourierVersion();
    now.drawing   = isDrawing();

    if (now.random)
    {
        float lowestHz = 0.0f;
        for (const auto& v : processor.getVoiceViews())
        {
            const float hz = v.frequencyHz.load (std::memory_order_relaxed);
            if (v.playingRandom.load (std::memory_order_relaxed)   // heard, as HEARD chooses: not muted by AT -> AMP, comb tails too
                && hz > 0.0f && (lowestHz == 0.0f || hz < lowestHz))
            {
                lowestHz = hz;
                for (size_t k = 0; k < now.levels.size(); ++k)
                    now.levels[k] = v.randomLevels[k].load (std::memory_order_relaxed);
            }
        }
    }

    const bool heardChanged = refreshHeard (heard);

    if (now.overtone > 0.0f)
        choppedAtZeroOvertone = false;   // the chop is heard now; the hint goes (the change repaints)

    if (! (now == shown))
    {
        const bool newSpectrum = now.fourierVersion != shown.fourierVersion;
        const bool newWave = newSpectrum || now.harmonics != shown.harmonics;
        if (now.drawing != shown.drawing)
            setTooltip (now.drawing ? drawTooltip : chopTooltip);
        shown = now;
        if (newSpectrum)
        {
            spectrum = processor.getHarmonicSpectrum();
            drawing = processor.getCycleDrawing();
            scale = CycleAnalysis::playingScale (spectrum);
        }
        if (newWave)
            CycleAnalysis::resynthesise (spectrum, shown.harmonics, customWave.data(), (int) customWave.size(), scale);
        repaint();
    }
    else if (heardChanged)
    {
        repaint();
    }
}

bool ShapeView::refreshHeard (const HeardCycle::Frame* heard)
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const double elapsed = juce::jlimit (0.0, 100.0, now - lastRefreshMs);
    lastRefreshMs = now;
    bool changed = false;

    if (heard != nullptr && ! drawMode)
    {
        heardFrame = *heard;
        if (heardShown)
            heardGlow.push (heardPath, now);   // the last cycle fades behind the new one (a ring's beat smears)
        heardPath = heardPathOf (heardFrame);
        lastHeardMs = now;
        changed = true;
    }

    const bool wanted = ! drawMode && now - lastHeardMs < heardHoldMs;
    if (wanted != heardShown)
    {
        heardShown = wanted;
        if (! heardShown && ! drawMode)
            heardGlow.push (heardPath, now);   // the last note's cycle fades out
        changed = true;
    }
    if (drawMode)
        heardGlow.clear();   // a moving line under the pointer would fight the drawing
    if (heardGlow.advance (now))
        changed = true;

    // The built cycle dims while HEARD shows, over 0.2 s, so short notes don't flash the strip.
    const float target = heardShown ? shapeDimmedAlpha : 1.0f;
    if (shapeAlpha != target)
    {
        const float step = (1.0f - shapeDimmedAlpha) * (float) (elapsed / shapeRampMs);
        shapeAlpha = shapeAlpha < target ? juce::jmin (target, shapeAlpha + step) : juce::jmax (target, shapeAlpha - step);
        changed = true;
    }
    return changed;
}

juce::Path ShapeView::heardPathOf (const HeardCycle::Frame& frame) const
{
    const auto inner = getLocalBounds().toFloat().reduced (4.0f, 3.0f);
    const float mid = inner.getCentreY(), halfHeight = inner.getHeight() * 0.5f / 1.2f;   // as the built cycle
    constexpr int n = HeardCycle::numBins;

    // A period under 256 samples leaves bins empty: fill each from its filled neighbours, round the cycle.
    std::array<float, (size_t) n> v = frame.values;
    int firstFilled = -1;
    for (int k = 0; k < n && firstFilled < 0; ++k)
        if (std::isfinite (v[(size_t) k]))
            firstFilled = k;
    juce::Path path;
    if (firstFilled < 0)
        return path;
    for (int k = firstFilled; k < firstFilled + n; )
    {
        int next = k + 1;
        while (next < firstFilled + n && ! std::isfinite (v[(size_t) (next % n)]))
            ++next;
        const float a = v[(size_t) (k % n)], b = v[(size_t) (next % n)];
        for (int j = k + 1; j < next; ++j)
            v[(size_t) (j % n)] = juce::jmap ((float) (j - k) / (float) (next - k), a, b);
        k = next;
    }

    for (int k = 0; k < n; ++k)
    {
        const float x = inner.getX() + inner.getWidth() * ((float) k + 0.5f) / (float) n;
        const float y = mid - v[(size_t) k] * halfHeight;
        if (k == 0) path.startNewSubPath (x, y);
        else        path.lineTo (x, y);
    }
    return path;
}

void ShapeView::paintLegend (juce::Graphics& g, juce::Rectangle<float> inner) const
{
    const auto font = neon::font (11.0f);
    const juce::String shapeWord (shapeLegend), heardWord (heardLegend);
    const float shapeWidth = juce::GlyphArrangement::getStringWidth (font, shapeWord);
    const float heardWidth = juce::GlyphArrangement::getStringWidth (font, heardWord);
    const float width = 5.0f + 12.0f + 4.0f + shapeWidth + 8.0f + 12.0f + 4.0f + heardWidth + 5.0f;

    float top = inner.getY() + 2.0f;
    if (const auto* text = caption())   // the caption plate is on row 1: move down if they would meet
    {
        const float captionRight = inner.getX() + 2.0f + juce::GlyphArrangement::getStringWidth (neon::font (12.0f), juce::String (text)) + 10.0f;
        if (captionRight + 6.0f > inner.getRight() - 2.0f - width)
            top += 18.0f;
    }
    const auto plate = juce::Rectangle<float> (inner.getRight() - 2.0f - width, top, width, 16.0f);
    g.setColour (neon::displayInset.withAlpha (0.85f));
    g.fillRect (plate);

    const float y = plate.getCentreY();
    float x = plate.getX() + 5.0f;
    g.setColour (neon::phosphorOf (neon::cyan).withAlpha (shapeDimmedAlpha));
    g.drawLine (x, y, x + 12.0f, y, 1.5f);
    x += 16.0f;
    g.setColour (neon::phosphorOf (neon::cyan).withAlpha (0.6f));
    g.setFont (font);
    g.drawText (shapeWord, juce::Rectangle<float> (x, plate.getY(), shapeWidth + 1.0f, plate.getHeight()), juce::Justification::centredLeft, false);
    x += shapeWidth + 8.0f;
    juce::Path swatch;
    swatch.startNewSubPath (x, y);
    swatch.lineTo (x + 12.0f, y);
    neon::strokeGlow (g, swatch, neon::cyan, 2.0f);
    x += 16.0f;
    neon::crt::drawGlowText (g, heardWord, juce::Rectangle<float> (x, plate.getY(), heardWidth + 1.0f, plate.getHeight()),
                             neon::phosphorOf (neon::cyan), font, juce::Justification::centredLeft, 0.3f);
}

void ShapeView::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    neon::drawPanel (g, bounds, neon::cyan);
    const auto inner = bounds.reduced (4.0f, 3.0f);
    const int steps = ChopSettings::stepsPerPattern * shown.comb;
    const float stepWidth = inner.getWidth() / (float) steps;

    // Chopped steps, shaded; step edges as faint lines (only where they are far enough apart to read).
    // Chopped steps also get an amber block along the bottom edge, like a lit step in a row of them.
    // A step shaded up to its depth, from the bottom, so the shading draws the depths.
    for (int s = 0; s < steps; ++s)
        if (const int depth = ChopSettings::depthOf (shown.depths, s % ChopSettings::stepsPerPattern); depth > 0)
        {
            const float strength = shown.overtone > 0.0f ? 1.0f : 0.4f;
            const float share = (float) depth / (float) ChopSettings::maxDepth;
            const auto column = juce::Rectangle<float> (inner.getX() + (float) s * stepWidth, inner.getY(), stepWidth, inner.getHeight());
            g.setColour (neon::amber.withAlpha (0.18f * strength));
            g.fillRect (column.withTop (column.getBottom() - column.getHeight() * share));
            g.setColour (neon::amber.withAlpha (0.75f * strength * (0.35f + 0.65f * share)));
            g.fillRect (column.withTop (column.getBottom() - 4.0f).reduced (stepWidth >= 6.0f ? 1.0f : 0.0f, 0.0f));
        }
    if (stepWidth >= 3.0f)
    {
        g.setColour (neon::cyan.withAlpha (0.12f));
        for (int s = 1; s < steps; ++s)
            g.drawVerticalLine ((int) (inner.getX() + (float) s * stepWidth), inner.getY(), inner.getBottom());
    }

    // The centre line and the wave.
    const float mid = inner.getCentreY(), halfHeight = inner.getHeight() * 0.5f / 1.2f;   // room for a little overshoot
    g.setColour (neon::cyan.withAlpha (0.2f));
    g.drawHorizontalLine ((int) mid, inner.getX(), inner.getRight());

    // The drawn cycle, faintly behind the wave it plays as (brighter while being drawn).
    const bool customShown = shown.custom && ! shown.random;
    if (const auto* line = dragging ? &pending : (customShown && drawing.has_value() ? &*drawing : nullptr))
    {
        juce::Path drawn;
        for (int i = 0; i <= CycleAnalysis::numPoints; ++i)   // back to point 0, to close the cycle
        {
            const float x = inner.getX() + inner.getWidth() * (float) i / (float) CycleAnalysis::numPoints;
            const float y = mid - (*line)[(size_t) (i % CycleAnalysis::numPoints)] * halfHeight;
            if (i == 0) drawn.startNewSubPath (x, y);
            else        drawn.lineTo (x, y);
        }
        g.setColour (neon::magenta.withAlpha (dragging ? 0.9f : 0.6f));
        g.strokePath (drawn, juce::PathStrokeType (1.5f));
    }

    juce::Path wave;
    const int points = juce::jmax (2, (int) inner.getWidth());
    for (int i = 0; i < points; ++i)
    {
        const float phase = ((float) i + 0.5f) / (float) points;
        const float y = mid - valueAt (phase) * halfHeight;
        const float x = inner.getX() + inner.getWidth() * phase;
        if (i == 0) wave.startNewSubPath (x, y);
        else        wave.lineTo (x, y);
    }
    if (shapeAlpha < 1.0f)
    {
        g.beginTransparencyLayer (shapeAlpha);   // v1.17.3: faint under HEARD, the halo and the core alike
        neon::strokeGlow (g, wave, neon::cyan, 1.5f);
        g.endTransparencyLayer();
    }
    else
    {
        neon::strokeGlow (g, wave, neon::cyan, 1.5f);
    }

    // v1.17.3: what the lowest voice plays, after RING, the envelope, DRIVE and the FILTER, at the
    // built cycle's scale; resonant overshoot past the strip is cut at its edge.
    {
        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (inner.toNearestInt());
        heardGlow.paint (g, neon::cyan, 2.0f);
        if (heardShown && ! heardPath.isEmpty())
            neon::strokeGlow (g, heardPath, neon::cyan, 2.0f);
    }

    // While DRAW is on, say what drawing does (or what it needs); on Random, that
    // DRAW does nothing there, and after a chop at OVERTONE 0, why nothing changed.
    // On a dark plate, so it reads over the wave where the two cross.
    if (const auto* text = this->caption())
    {
        const auto font = neon::font (12.0f);
        const juce::String captionText (text);
        const auto plate = juce::Rectangle<float> (inner.getX() + 2.0f, inner.getY() + 2.0f,
                                                   juce::GlyphArrangement::getStringWidth (font, captionText) + 10.0f, 16.0f);
        g.setColour (neon::displayInset.withAlpha (0.85f));
        g.fillRect (plate);
        neon::crt::drawGlowText (g, captionText, plate, neon::phosphorOf (neon::magenta).withAlpha (text == drawCaption ? 1.0f : 0.7f),
                                 font, juce::Justification::centred, 0.3f);
    }

    if (heardShown)
        paintLegend (g, inner);
}

const char* ShapeView::caption() const noexcept
{
    if (drawMode)
        return shown.random ? randomDrawCaption : shown.drawing ? drawCaption : needsCustomCaption;
    if (choppedAtZeroOvertone && shown.overtone <= 0.0f)
        return overtoneZeroCaption;
    return nullptr;
}

void ShapeView::mouseDown (const juce::MouseEvent& e)
{
    if (isDrawing())
    {
        if (e.getNumberOfClicks() > 1)
            return;   // the second press of a double-click: mouseDoubleClick clears the drawing
        pending = drawing.has_value() ? *drawing : playingCycle();
        dragging = true;
        lastPoint = pointAt (e.position);
        pending[(size_t) lastPoint.index] = lastPoint.value;
        repaint();
        return;
    }

    const int step = stepAt ((float) e.x);
    if (step < 0)
        return;
    paintChopped = ((processor.getChopPattern() >> step) & 1u) == 0;   // the click flips this step
    if (shown.overtone <= 0.0f && ! std::exchange (choppedAtZeroOvertone, true))
        repaint();   // say why the shape did not change
    lastStep = step;
    downAt = e.position;
    drawingDepths = false;
    processor.setChopStep (step, paintChopped);
    refresh();
}

void ShapeView::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging)   // draw from the last point to this one, filling the points in between
    {
        const auto to = pointAt (e.position);
        const int span = std::abs (to.index - lastPoint.index);
        const int direction = to.index >= lastPoint.index ? 1 : -1;
        for (int n = 1; n <= span; ++n)
        {
            const int index = lastPoint.index + n * direction;
            pending[(size_t) index] = juce::jmap ((float) n / (float) span, lastPoint.value, to.value);
        }
        pending[(size_t) to.index] = to.value;
        lastPoint = to;
        repaint();
        return;
    }

    // Once the pointer has moved, the press draws depths. Each step the pointer
    // passes takes its height; the step pressed first takes it too, undoing the click's toggle.
    if (! drawingDepths)
    {
        if (e.position.getDistanceFrom (downAt) < 4.0f)
            return;
        drawingDepths = true;
        if (lastStep >= 0)
            processor.setChopDepth (lastStep, depthAt (downAt.y));   // the pressed step: where it was pressed
    }
    const int step = stepAt ((float) e.x);
    if (step < 0)
        return;
    const int depth = depthAt ((float) e.y);
    if (lastStep < 0 || step == lastStep)
        processor.setChopDepth (step, depth);
    else
        for (int s = lastStep + (step > lastStep ? 1 : -1); ; s += (step > lastStep ? 1 : -1))   // a fast drag fills the steps it skipped
        {
            processor.setChopDepth (s, depth);
            if (s == step)
                break;
        }
    lastStep = step;
    refresh();
}

void ShapeView::mouseUp (const juce::MouseEvent&)
{
    if (! std::exchange (dragging, false))
        return;
    processor.setCycleDrawing (pending, CycleAnalysis::analyse (pending));
    refresh();
    repaint();
}

void ShapeView::mouseDoubleClick (const juce::MouseEvent&)
{
    if (! isDrawing())
    {
        processor.setChopDepths (ChopSettings::defaultDepths);   // back to every second step
        refresh();
        return;
    }
    dragging = false;
    processor.setCycleDrawing (std::nullopt, HarmonicSpectrum::sine());
    refresh();
    repaint();
}

ShapeView::DrawPoint ShapeView::pointAt (juce::Point<float> position) const noexcept
{
    const auto inner = getLocalBounds().toFloat().reduced (4.0f, 3.0f);
    const float mid = inner.getCentreY(), halfHeight = inner.getHeight() * 0.5f / 1.2f;   // as paint() draws the wave
    const float fraction = (position.x - inner.getX()) / juce::jmax (1.0f, inner.getWidth());
    return { juce::jlimit (0, CycleAnalysis::numPoints - 1, juce::roundToInt (fraction * (float) CycleAnalysis::numPoints)),
             juce::jlimit (-1.0f, 1.0f, (mid - position.y) / juce::jmax (1.0f, halfHeight)) };
}

CycleAnalysis::Cycle ShapeView::playingCycle() const noexcept
{
    CycleAnalysis::Cycle c {};
    CycleAnalysis::resynthesise (spectrum, shown.harmonics, c.data(), (int) c.size(), scale);
    for (auto& v : c)
        v = juce::jlimit (-1.0f, 1.0f, v);
    return c;
}

float ShapeView::valueAt (float phase) const noexcept
{
    float x;
    if (shown.random)
        x = shown.levels[(size_t) juce::jmin ((int) (phase * (float) RandomStepOscillator::numSteps), RandomStepOscillator::numSteps - 1)];
    else if (shown.custom)   // CUSTOM's wave, between its precomputed points
    {
        const float position = phase * (float) customWavePoints;
        const int i = juce::jlimit (0, customWavePoints - 1, (int) position);
        x = juce::jmap (position - (float) i, customWave[(size_t) i], customWave[(size_t) ((i + 1) % customWavePoints)]);
    }
    else switch (shown.waveform)
    {
        case PolyBlepOscillator::square:   x = phase < 0.5f ? 1.0f : -1.0f; break;
        case PolyBlepOscillator::triangle: x = phase < 0.5f ? 4.0f * phase - 1.0f : 3.0f - 4.0f * phase; break;
        case PolyBlepOscillator::sawtooth: x = 2.0f * phase - 1.0f; break;
        default:                           x = std::sin (juce::MathConstants<float>::twoPi * phase); break;
    }

    const int segment = juce::jmin ((int) (phase * (float) (ChopSettings::stepsPerPattern * shown.comb)), ChopSettings::stepsPerPattern * shown.comb - 1);
    if (const int depth = ChopSettings::depthOf (shown.depths, segment % ChopSettings::stepsPerPattern); depth > 0)
        x *= 1.0f - shown.overtone * (float) depth / (float) ChopSettings::maxDepth;

    if (shown.foldMix > 0.0f)
        x += shown.foldMix * (Sculpt::fastSin (juce::MathConstants<float>::halfPi * shown.drive * x) - x);
    return x;
}

int ShapeView::stepAt (float x) const noexcept
{
    const auto inner = getLocalBounds().toFloat().reduced (4.0f, 3.0f);
    const float fraction = (x - inner.getX()) / juce::jmax (1.0f, inner.getWidth());
    if (fraction < 0.0f || fraction >= 1.0f)
        return -1;
    const int steps = ChopSettings::stepsPerPattern * shown.comb;
    return juce::jmin ((int) (fraction * (float) steps), steps - 1) % ChopSettings::stepsPerPattern;
}

int ShapeView::depthAt (float y) const noexcept
{
    const auto inner = getLocalBounds().toFloat().reduced (4.0f, 3.0f);
    const float height = juce::jlimit (0.0f, 1.0f, (inner.getBottom() - y) / juce::jmax (1.0f, inner.getHeight()));
    return juce::roundToInt (height * (float) ChopSettings::maxDepth);
}
