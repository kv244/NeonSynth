// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include "plugin/NeonSynthProcessor.h"
#include "gui/NeonStyle.h"

/**
    The GRAIN page's two views (v1.16.5, layout spec section 1.3):

    GrainView: the sample's waveform with the cloud on it. The band SPRAY reaches around
    POSITION; each sounding grain (up to 8 per voice, from the voices' telemetry) as a column its
    own length wide, in its pan's colour (cyan left, phosphor centre, amber right), with a
    window-shaped cap; the scan head as a magenta line, tagged "HELD" while FREEZE holds it or,
    with SCAN SYNC, with the note length and direction ("< 1/4"), and a short ghost trail while it
    moves. A caption names what it draws from (SIZE, its spread, SPRAY). Drag anywhere to move
    POSITION (as SampleView does); with a cloud playing, POSITION moves so that the head (POSITION
    plus the scan's offset, which FREEZE holds) lands under the mouse.

    GrainField: the stereo field under it, L to R. A band PAN SPREAD wide around the voice's own
    pan (its pitch times WIDTH, D4), a triangle at that pan, and each grain a dot at its own
    place, in four lanes so they do not overlap.

    Both read the parameters and the processor's VoiceViews (lock-free) in refresh(), from the
    editor's 30 Hz timer while the page is shown, and repaint only when something shown changed.
    With no note playing there are no grains, and the head is drawn at POSITION.
*/
namespace grainview
{
    /** What both views draw, gathered once per refresh. */
    struct Snapshot
    {
        float position = 0.5f, spray = 0.1f, sizeMs = 80.0f, sizeSpread = 0.0f, panSpread = 0.0f, scan = 0.0f;
        bool freeze = false, scanSync = false, granular = false;
        float head = 0.5f;           // the first sounding cloud's head, else POSITION
        bool  headLive = false;      // a cloud is playing (the head comes from it)
        float voicePan = 0.0f;       // that voice's own pan (pitch x WIDTH), else WIDTH's centre
        float sampleSeconds = 0.0f;
        struct Grain
        {
            float position = 0.0f, pan = 0.0f, seconds = 0.0f;
            bool operator== (const Grain&) const = default;
        };
        std::vector<Grain> grains;   // reserved once: refresh() never allocates after the first

        bool operator== (const Snapshot&) const = default;
    };

    /** A grain's colour by its place: cyan at the left, phosphor in the centre, amber at the right. */
    juce::Colour panColour (float pan);
}

class GrainView : public juce::Component,
                  public juce::SettableTooltipClient
{
public:
    GrainView (NeonSynthProcessor& p, juce::AudioProcessorValueTreeState& state);

    /** Re-reads the parameters, the sample and the voices; repaints if anything changed. */
    void refresh (const grainview::Snapshot& now);

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;

    /** The tag over the head ("HELD", "< 1/4" or nothing), for the tests. */
    juce::String getHeadTag() const;

private:
    static constexpr int numBuckets = 384;
    static constexpr int trailLength = 6;

    juce::Rectangle<float> inner() const noexcept   { return getLocalBounds().toFloat().reduced (4.0f, 3.0f); }
    float xFor (float fraction) const noexcept;
    float fractionAt (float x) const noexcept;
    float positionAt (float x) const noexcept;   // the POS a drag at x sets (dragOffset)

    NeonSynthProcessor& processor;
    juce::AudioProcessorValueTreeState& apvts;
    grainview::Snapshot shown;
    juce::String shownHash;
    bool peaksBuilt = false;
    std::vector<std::pair<float, float>> peaks = std::vector<std::pair<float, float>> ((size_t) numBuckets);
    std::array<float, trailLength> trail {};   // the head's last places, newest first (-1 = none)
    neon::crt::CachedPainter waveform;
    bool dragging = false;
    float dragOffset = 0.0f;   // the head's offset from POS (0..1) when the drag began; 0 with no cloud

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GrainView)
};

class GrainField : public juce::Component,
                   public juce::SettableTooltipClient
{
public:
    GrainField();

    void refresh (const grainview::Snapshot& now);
    void paint (juce::Graphics& g) override;

private:
    grainview::Snapshot shown;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GrainField)
};
