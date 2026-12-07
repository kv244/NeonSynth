// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include "gui/Page.h"
#include "gui/LoopView.h"
#include "gui/FeedbackLfoTag.h"
#include "plugin/NeonSynthProcessor.h"

/**
    The FEEDBACK page: one panel over the whole middle row, in its own colour
    (neon::hot), titled "> FEEDBACK", laid out as in the mock-up Julian approved on 29 Nov 2026:
    the live picture of the voice's loop (LoopView) on the left, and the four knobs in a 2 x 2
    grid on the right: -> PITCH, -> FOLD (top), -> DELAY, TUNE (bottom), each with its name and
    readout under it. v1.16.1 added VEL in the third row; v1.16.5 LFO beside it (LFO FEEDBACK, the
    MODULATION LFO scaling the three routes), with its tag over the loop picture (FeedbackLfoTag.h).

    -> PITCH and -> FOLD act on the Oscillator and Random sources only: on Sample and Granular
    they are dimmed and their hints say why (as INDEX on the RING tab). TUNE snaps to whole and
    half ratios (0.25, 0.5, 1, 1.5 ... 4) unless Shift is held (decision D6).
*/
class FeedbackPage : public Page
{
public:
    FeedbackPage (NeonSynthProcessor& processor, juce::AudioProcessorValueTreeState& apvts);
    ~FeedbackPage() override;

    /** The panel: the whole page. */
    static inline const juce::Rectangle<int> panel = area;

    /** Where the page's controls go (design coordinates): the panel under its title row. */
    static juce::Rectangle<int> contentArea() noexcept   { return panel.reduced (16, 8).withTrimmedTop (30); }

    // The layout, on the design grid (inside contentArea()).
    static inline const juce::Rectangle<int> loopArea { 444, 394, LoopView::designWidth, LoopView::designHeight };
    static constexpr int dividerX = 986;                    // the dotted line between the picture and the knobs
    static constexpr int knobColumns[] = { 1020, 1160 };    // each knob's left edge (70 wide)
    static constexpr int knobRows[] = { 386, 462, 538 };    // each knob's top (42 high); name +42, readout +56

    void layoutPage() override;
    void paintPanels (juce::Graphics& g) override;
    void paintLabels (juce::Graphics& g) override;
    void refresh() override;
    void paintOverChildren (juce::Graphics& g) override;   // the LFO FEEDBACK tag

private:
    /** TUNE: a knob that snaps to whole and half ratios unless Shift is held. */
    struct TuneKnob : juce::Slider
    {
        double snapValue (double attemptedValue, DragMode) override;
        /** Without Shift a wheel notch is too small to leave a snapped ratio: it is made four times
            larger, so each notch steps to the next ratio (about one step on the skewed knob). */
        void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;
    };

    void setUpKnob (juce::Slider& knob, const char* parameterId);
    void updateReadouts();
    void updateUsability (bool usable);

    NeonSynthProcessor& synthProcessor;
    juce::AudioProcessorValueTreeState& apvts;
    std::atomic<float>* pitchValue = nullptr;
    std::atomic<float>* foldValue = nullptr;
    std::atomic<float>* delayValue = nullptr;
    std::atomic<float>* tuneValue = nullptr;
    std::atomic<float>* velValue = nullptr;
    std::atomic<float>* lfoValue = nullptr;
    std::atomic<float>* sourceValue = nullptr;

    LoopView loopView;
    juce::Slider pitchKnob, foldKnob, delayKnob;
    TuneKnob tuneKnob;
    juce::Slider velKnob;   // v1.16.1: VEL -> FEEDBACK, scales the three routes by velocity
    juce::Slider lfoKnob;   // v1.16.5: LFO FEEDBACK, scales the three routes by 1 + LFO x this
    juce::Label pitchReadout, foldReadout, delayReadout, tuneReadout, velReadout, lfoReadout;
    static constexpr int numKnobs = 6;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, numKnobs> attachments;
    FeedbackLfoTag::State lfoTag;
    bool pitchAndFoldUsable = true;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FeedbackPage)
};
