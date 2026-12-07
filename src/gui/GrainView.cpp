// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/GrainView.h"
#include "gui/CrtFrame.h"
#include "gui/GrainPage.h"
#include "dsp/GrainMovement.h"

namespace grainview
{
    juce::Colour panColour (float pan)
    {
        const float p = juce::jlimit (-1.0f, 1.0f, pan);
        return p < 0.0f ? neon::crt::phosphor.interpolatedWith (neon::cyan, -p)
                        : neon::crt::phosphor.interpolatedWith (neon::amber, p);
    }
}

namespace
{
    constexpr float columnTop = 40.0f;   // the grains' columns start this far below the view's top
    constexpr float capHeight = 18.0f;   // the window-shaped cap on each column

    /** A tag above the head: a small box with the text, lit (FREEZE) or dark with a magenta edge (SYNC). */
    void drawTag (juce::Graphics& g, const juce::String& text, float x, float top, float leftLimit, float rightLimit, bool lit)
    {
        const auto face = neon::font (11.0f, true);
        const float w = juce::GlyphArrangement::getStringWidth (face, text) + 12.0f;
        auto box = juce::Rectangle<float> (w, 15.0f).withCentre ({ x, top + 9.5f });
        box.setX (juce::jlimit (leftLimit, juce::jmax (leftLimit, rightLimit - w), box.getX()));
        g.setColour (lit ? neon::magenta.withAlpha (0.85f) : neon::displayInset.withAlpha (0.92f));
        g.fillRect (box);
        g.setColour (neon::magenta.withAlpha (lit ? 1.0f : 0.8f));
        g.drawRect (box, 1.0f);
        g.setFont (face);
        g.setColour (lit ? neon::displayInset : neon::crt::frame::lit (neon::magenta));
        g.drawText (text, box, juce::Justification::centred, false);
    }
}

//==============================================================================
GrainView::GrainView (NeonSynthProcessor& p, juce::AudioProcessorValueTreeState& state)
    : processor (p), apvts (state)
{
    trail.fill (-1.0f);
    setTooltip ("The grain cloud on the sample: the magenta line is the scan head (drag to move POS), the band is where "
                "SPRAY reaches, each column a sounding grain as long as it is, coloured by where it sits left or right");
}

void GrainView::refresh (const grainview::Snapshot& now)
{
    bool changed = false;
    processor.withCurrentSample ([&] (const SampleData* sample)
    {
        const auto hash = sample != nullptr ? sample->getHash() : juce::String();
        if (peaksBuilt && hash == shownHash)
            return;
        peaksBuilt = true;
        shownHash = hash;
        peaks.assign ((size_t) numBuckets, { 0.0f, 0.0f });
        if (sample != nullptr)
        {
            // From the 1/4-rate copy, as SampleView: plenty for a few hundred pixels.
            const int level = SampleData::numLevels - 1;
            const int n = sample->getLength (level);
            const float* data = sample->getData (level);
            for (int b = 0; b < numBuckets; ++b)
            {
                const int from = (int) ((juce::int64) b * n / numBuckets);
                const int to   = juce::jmax (from + 1, (int) ((juce::int64) (b + 1) * n / numBuckets));
                float lo = 0.0f, hi = 0.0f;
                for (int i = from; i < juce::jmin (to, n); ++i)
                {
                    lo = juce::jmin (lo, data[i]);
                    hi = juce::jmax (hi, data[i]);
                }
                peaks[(size_t) b] = { lo, hi };
            }
        }
        waveform.invalidate();
        changed = true;
    });

    // The ghost trail: the head's last places while it moves (a held or still head has none).
    if (now.headLive && now.head != trail[0])
    {
        std::rotate (trail.rbegin(), trail.rbegin() + 1, trail.rend());
        trail[0] = now.head;
        changed = true;
    }
    else if (! now.headLive && trail[0] >= 0.0f)
    {
        trail.fill (-1.0f);
        changed = true;
    }

    if (! (now == shown))
    {
        shown = now;
        changed = true;
    }
    if (changed)
        repaint();
}

juce::String GrainView::getHeadTag() const
{
    if (shown.freeze)
        return "HELD";
    if (shown.scanSync && shown.scan != 0.0f)
        return GrainPage::scanText (shown.scan, true);
    return {};
}

void GrainView::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    const auto in = inner();
    const float mid = in.getCentreY(), halfHeight = in.getHeight() * 0.5f;

    waveform.paint (g, getLocalBounds(), [&] (juce::Graphics& wg)
    {
        neon::drawPanel (wg, bounds, neon::cyan);
        wg.setColour (neon::cyan.withAlpha (0.55f));
        for (int b = 0; b < numBuckets; ++b)
        {
            const float x0 = in.getX() + in.getWidth() * (float) b / (float) numBuckets;
            const float x1 = in.getX() + in.getWidth() * (float) (b + 1) / (float) numBuckets;
            const auto [lo, hi] = peaks[(size_t) b];
            const float reach = juce::jmax (std::abs (lo), std::abs (hi)) * halfHeight * 0.92f;   // mirrored peaks
            wg.fillRect (juce::Rectangle<float> (x0, mid - reach, x1 - x0 + 0.5f, 2.0f * reach + 1.0f));
        }
        wg.setColour (neon::displayInset.withAlpha (0.35f));   // the scanlines over the trace
        for (float y = in.getY(); y < in.getBottom(); y += 3.0f)
            wg.fillRect (juce::Rectangle<float> (in.getX(), y, in.getWidth(), 1.0f));
    });

    // SPRAY's band around POSITION.
    {
        const float half = 0.5f * juce::jlimit (0.0f, 1.0f, shown.spray);
        const float x0 = xFor (shown.position - half), x1 = xFor (shown.position + half);
        g.setColour (neon::magenta.withAlpha (0.16f));
        g.fillRect (juce::Rectangle<float> (x0, in.getY(), juce::jmax (1.0f, x1 - x0), in.getHeight()));
        g.setColour (neon::magenta.withAlpha (0.35f));
        g.fillRect (juce::Rectangle<float> (x0, in.getY(), 1.0f, in.getHeight()));
        g.fillRect (juce::Rectangle<float> (x1 - 1.0f, in.getY(), 1.0f, in.getHeight()));
    }

    // The grains: a column each, its own length wide, in its pan's colour, with a window-shaped cap.
    const float seconds = juce::jmax (0.001f, shown.sampleSeconds);
    const float top = in.getY() + columnTop;
    for (size_t i = 0; i < shown.grains.size(); ++i)
    {
        const auto& grain = shown.grains[i];
        const float w = juce::jmax (2.0f, grain.seconds / seconds * in.getWidth());
        const float x = xFor (grain.position);
        const auto colour = grainview::panColour (grain.pan);
        const float alpha = 0.40f - 0.22f * (float) (i % 8) / 7.0f;   // the telemetry's newest-first order within a voice
        g.setColour (colour.withAlpha (alpha));
        g.fillRect (juce::Rectangle<float> (x, top, w, in.getBottom() - top));
        juce::Path cap;
        cap.startNewSubPath (x, top);
        for (int k = 0; k <= 12; ++k)
        {
            const float u = (float) k / 12.0f, window = 4.0f * u * (1.0f - u);
            cap.lineTo (x + w * u, top - capHeight * window * window);
        }
        cap.closeSubPath();
        g.setColour (colour.withAlpha (alpha + 0.2f));
        g.fillPath (cap);
    }

    // The head, its ghost trail and its tag.
    for (int t = trailLength - 1; t >= 1; --t)
        if (trail[(size_t) t] >= 0.0f)
        {
            g.setColour (neon::magenta.withAlpha (0.30f * (1.0f - (float) t / (float) trailLength)));
            g.fillRect (juce::Rectangle<float> (xFor (trail[(size_t) t]) - 0.5f, in.getY(), 1.0f, in.getHeight()));
        }
    const float headX = xFor (shown.head);
    neon::drawGlowLine (g, headX, in.getY(), in.getBottom(), neon::magenta);
    if (const auto tag = getHeadTag(); tag.isNotEmpty())
        drawTag (g, tag, headX, in.getY() + 2.0f, in.getX() + 2.0f, in.getRight() - 2.0f, shown.freeze);

    // The caption: what the view draws from, and the sample's length.
    g.setFont (neon::font (12.0f));
    g.setColour (neon::crt::phosphorDim);
    const int sizeSpread = juce::roundToInt (shown.sizeSpread * 100.0f);
    const auto caption = "SIZE " + juce::String (juce::roundToInt (shown.sizeMs)) + " ms"
                       + (sizeSpread > 0 ? juce::String (juce::CharPointer_UTF8 (" \xc2\xb1")) + juce::String (sizeSpread) + "%" : juce::String())
                       + "  SPRAY " + juce::String (juce::roundToInt (shown.spray * 100.0f)) + "%";
    g.drawText (caption, juce::Rectangle<float> (in.getX() + 8.0f, in.getY() + 4.0f, in.getWidth() * 0.5f, 16.0f), juce::Justification::centredLeft, false);
    if (shown.sampleSeconds > 0.0f)
        g.drawText (juce::String (shown.sampleSeconds, 1) + " s", juce::Rectangle<float> (in.getRight() - 68.0f, in.getBottom() - 20.0f, 60.0f, 16.0f),
                    juce::Justification::centredRight, false);
}

void GrainView::mouseDown (const juce::MouseEvent& e)
{
    if (auto* param = apvts.getParameter ("grPos"))
    {
        // With a cloud playing the head is POS plus the scan's offset (held by FREEZE): keep that
        // offset for the gesture, so the head, not POS, goes where the mouse is. No cloud: the head is POS.
        dragOffset = 0.0f;
        if (shown.headLive)
        {
            dragOffset = shown.head - juce::jlimit (0.0f, 1.0f, shown.position);
            dragOffset -= std::floor (dragOffset);
        }
        dragging = true;
        param->beginChangeGesture();
        param->setValueNotifyingHost (positionAt ((float) e.x));
    }
}

void GrainView::mouseDrag (const juce::MouseEvent& e)
{
    if (auto* param = apvts.getParameter ("grPos"); param != nullptr && dragging)
        param->setValueNotifyingHost (positionAt ((float) e.x));
}

float GrainView::positionAt (float x) const noexcept
{
    float p = fractionAt (x) - dragOffset;   // POS that puts the head (POS + offset, wrapped) at x
    if (p < 0.0f)
        p += 1.0f;
    return juce::jlimit (0.0f, 1.0f, p);
}

void GrainView::mouseUp (const juce::MouseEvent&)
{
    if (auto* param = apvts.getParameter ("grPos"); param != nullptr && dragging)
        param->endChangeGesture();
    dragging = false;
}

float GrainView::xFor (float fraction) const noexcept
{
    const auto in = inner();
    return in.getX() + in.getWidth() * juce::jlimit (0.0f, 1.0f, fraction);
}

float GrainView::fractionAt (float x) const noexcept
{
    const auto in = inner();
    return juce::jlimit (0.0f, 1.0f, (x - in.getX()) / juce::jmax (1.0f, in.getWidth()));
}

//==============================================================================
GrainField::GrainField()
{
    setInterceptsMouseClicks (false, false);
    setTooltip ("The stereo field: each dot a sounding grain at its place, the triangle the voice's own pan (its pitch "
                "times WIDTH), the band as far as PAN SPREAD lets grains go");
}

void GrainField::refresh (const grainview::Snapshot& now)
{
    if (now == shown)
        return;
    shown = now;
    repaint();
}

void GrainField::paint (juce::Graphics& g)
{
    namespace frame = neon::crt::frame;
    const auto bounds = getLocalBounds().toFloat();
    neon::drawPanel (g, bounds, neon::cyan);
    const auto in = bounds.reduced (14.0f, 4.0f);
    const auto xFor = [&in] (float pan) { return in.getX() + in.getWidth() * 0.5f * (juce::jlimit (-1.0f, 1.0f, pan) + 1.0f); };

    // PAN SPREAD's band around the voice's pan, held to the field.
    const float half = juce::jlimit (0.0f, 1.0f, shown.panSpread);
    if (half > 0.0f)
    {
        const float x0 = xFor (shown.voicePan - half), x1 = xFor (shown.voicePan + half);
        g.setColour (neon::magenta.withAlpha (0.14f));
        g.fillRect (juce::Rectangle<float> (x0, bounds.getY() + 2.0f, x1 - x0, bounds.getHeight() - 4.0f));
        g.setColour (neon::magenta.withAlpha (0.6f));
        g.fillRect (juce::Rectangle<float> (x0, bounds.getY() + 2.0f, 1.0f, bounds.getHeight() - 4.0f));
        g.fillRect (juce::Rectangle<float> (x1 - 1.0f, bounds.getY() + 2.0f, 1.0f, bounds.getHeight() - 4.0f));
    }

    // The centre line and seven ticks on the floor.
    g.setColour (neon::cyan.withAlpha (0.25f));
    g.fillRect (juce::Rectangle<float> (xFor (0.0f) - 0.5f, bounds.getY() + 4.0f, 1.0f, bounds.getHeight() - 8.0f));
    for (int t = 0; t < 7; ++t)
        g.fillRect (juce::Rectangle<float> (xFor (-1.0f + 2.0f * (float) (t + 1) / 8.0f) - 0.5f, bounds.getBottom() - 8.0f, 1.0f, 4.0f));
    frame::drawLabel (g, "L", { bounds.getX() + 5.0f, bounds.getY() + 3.0f, 12.0f, 14.0f }, neon::cyan);
    frame::drawLabel (g, "R", { bounds.getRight() - 15.0f, bounds.getY() + 3.0f, 12.0f, 14.0f }, neon::amber);

    // The voice's own pan: a triangle on the floor.
    {
        const float x = xFor (shown.voicePan), y = bounds.getBottom() - 3.0f;
        juce::Path tri;
        tri.addTriangle (x - 5.0f, y, x + 5.0f, y, x, y - 7.0f);
        g.setColour (neon::crt::phosphor.withAlpha (0.9f));
        g.fillPath (tri);
    }

    // Each grain a dot at its place, in four lanes.
    const float laneTop = bounds.getY() + 9.0f, laneStep = (bounds.getHeight() - 20.0f) / 3.0f;
    for (size_t i = 0; i < shown.grains.size(); ++i)
    {
        const auto& grain = shown.grains[i];
        const float alpha = 1.0f - 0.5f * (float) (i % 8) / 7.0f;
        neon::drawPhosphorDot (g, { xFor (grain.pan), laneTop + laneStep * (float) (i % 4) }, grainview::panColour (grain.pan), 5.2f, alpha);
    }
}
