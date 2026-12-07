// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include "gui/Page.h"
#include "gui/GrainView.h"
#include "plugin/NeonSynthProcessor.h"

/**
    The GRAIN page (v1.16.5, the fourth tab, Ctrl+4; layout spec section 1, approved by Julian):
    one panel over the middle row in neon::magenta, the grain knobs' colour. On the left the large
    view of the sample and its cloud (GrainView) over the stereo field (GrainField); right of a
    dotted line the four new controls: SIZE SPREAD and PAN SPREAD (knobs), FREEZE and SCAN SYNC
    (switches), their hints, and the head's place.

    SOURCE's grain knobs (POS, SCAN, SIZE, DENS, SPRAY, JITTER) stay in SOURCE beside the page and
    are not repeated here (two controls with one ID would break the find-by-ID tests); the view
    shows what it draws from in a caption instead. For any source but Granular the controls are
    dimmed (they stay live) and their hints say what they act on, as FeedbackPage does.
*/
class GrainPage : public Page
{
public:
    GrainPage (NeonSynthProcessor& processor, juce::AudioProcessorValueTreeState& apvts);
    ~GrainPage() override;

    static inline const juce::Rectangle<int> panel = area;

    // The layout, on the design grid.
    static inline const juce::Rectangle<int> viewArea  { 444, 394, 584, 150 };
    static inline const juce::Rectangle<int> fieldArea { 444, 552, 584, 46 };
    static constexpr int dividerX = 1044;
    static constexpr int knobX[] = { 1072, 1170 };     // SIZE SPREAD, PAN SPREAD (70 x 42 at y 386)
    static constexpr int knobY = 386;
    static inline const juce::Rectangle<int> freezeArea   { 1058, 474, 90, 28 };
    static inline const juce::Rectangle<int> scanSyncArea { 1158, 474, 90, 28 };
    static inline const juce::Rectangle<int> headArea     { 1104, 584, 144, 14 };

    /**
        SCAN's readout in SOURCE's strip: "frozen" at 0; "+0.50x" without SCAN SYNC; with it
        the note length and direction, "1 bar >" going forward, "< 1/4" going back.
    */
    static juce::String scanText (float scan, bool sync);

    void layoutPage() override;
    void paintPanels (juce::Graphics& g) override;
    void paintLabels (juce::Graphics& g) override;
    void refresh() override;

    /** The head's readout ("50% held", "37%  < 1/4", "37%"), for the tests. */
    juce::String getHeadText() const   { return headReadout.getText(); }

private:
    void setUpKnob (juce::Slider& knob, const char* parameterId);
    void setUpSwitch (juce::TextButton& button, const char* parameterId);
    void updateReadouts();
    void updateUsability (bool usable);
    void gather();

    NeonSynthProcessor& synthProcessor;
    juce::AudioProcessorValueTreeState& apvts;
    std::atomic<float>* sizeSpreadValue = nullptr;
    std::atomic<float>* panSpreadValue = nullptr;
    std::atomic<float>* freezeValue = nullptr;
    std::atomic<float>* scanSyncValue = nullptr;
    std::atomic<float>* sourceValue = nullptr;
    std::atomic<float>* posValue = nullptr;
    std::atomic<float>* scanValue = nullptr;
    std::atomic<float>* sizeValue = nullptr;
    std::atomic<float>* sprayValue = nullptr;
    std::atomic<float>* widthValue = nullptr;

    grainview::Snapshot snapshot;   // gathered once per refresh, drawn by both views
    GrainView grainView;
    GrainField grainField;
    juce::Slider sizeSpreadKnob, panSpreadKnob;
    juce::Label sizeSpreadReadout, panSpreadReadout, headReadout;
    juce::TextButton freezeButton { "FREEZE" }, scanSyncButton { "SCAN SYNC" };
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 2> knobAttachments;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, 2> switchAttachments;
    bool usable = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GrainPage)
};
