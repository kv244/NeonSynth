// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include "gui/Page.h"
#include "gui/FxViews.h"
#include "plugin/NeonSynthProcessor.h"

/**
    The FX page (v1.15.0 "Space"): the effects on the summed voices, laid out as in the mock-up
    Julian approved on 30 Nov 2026, in its own colour (neon::violet). One panel over the middle
    row, titled "> FX", holding three boxes left to right in signal order, joined by arrows:

      CHORUS  its picture; RATE, DEPTH, MIX
      ECHO    its repeats strip, SYNC and PING-PONG; TIME (a division menu while SYNC is on),
              FEEDBACK, TONE, MIX
      REVERB  its decay picture; SIZE, DAMPING, MIX (v1.15.1)

    Each box has a light in its header, lit while its MIX is above 0 (the stage is running),
    and MIX is always its right-most knob. Every knob has its name and readout under it, and
    each box a one-line hint at the bottom.
*/
class FxPage : public Page
{
public:
    FxPage (NeonSynthProcessor& processor, juce::AudioProcessorValueTreeState& apvts);
    ~FxPage() override;

    /** The panel: the whole page. */
    static inline const juce::Rectangle<int> panel = area;

    // The three boxes, on the design grid.
    static inline const juce::Rectangle<int> chorusBox { 444, 392, 222, 226 };
    static inline const juce::Rectangle<int> echoBox   { 686, 392, 318, 226 };
    static inline const juce::Rectangle<int> reverbBox { 1024, 392, 224, 226 };
    static constexpr int viewTop = 422, viewHeight = 78;
    static constexpr int knobTop = 510;           // each knob 42 high; name +42, readout +56
    static constexpr int hintTop = 596;
    static constexpr int chorusKnobX[] = { 452, 522, 592 };          // 70 wide
    static constexpr int echoKnobX[]   = { 696, 772, 848, 924 };     // 74 wide
    static constexpr int reverbKnobX[] = { 1032, 1102, 1172 };       // 70 wide

    /** Where a box's light is (its centre), in design coordinates. */
    static juce::Point<float> lightCentre (juce::Rectangle<int> box) noexcept
    {
        return { (float) box.getX() + 14.0f, 404.0f };
    }

    void layoutPage() override;
    void paintPanels (juce::Graphics& g) override;
    void paintLabels (juce::Graphics& g) override;
    void refresh() override;
    void paint (juce::Graphics& g) override;   // the lights

private:
    void setUpKnob (juce::Slider& knob, const juce::String& id);
    void setUpReadout (juce::Label& label);
    void setUpSwitch (juce::TextButton& button, const juce::String& id);
    void updateReadouts();
    void showSync (bool sync);

    NeonSynthProcessor& synthProcessor;
    juce::AudioProcessorValueTreeState& apvts;

    std::atomic<float>* chorusRateValue = nullptr;
    std::atomic<float>* chorusDepthValue = nullptr;
    std::atomic<float>* chorusMixValue = nullptr;
    std::atomic<float>* echoSyncValue = nullptr;
    std::atomic<float>* echoDivisionValue = nullptr;
    std::atomic<float>* echoFeedbackValue = nullptr;
    std::atomic<float>* echoToneValue = nullptr;
    std::atomic<float>* echoPingPongValue = nullptr;
    std::atomic<float>* echoMixValue = nullptr;
    std::atomic<float>* reverbSizeValue = nullptr;
    std::atomic<float>* reverbDampingValue = nullptr;
    std::atomic<float>* reverbMixValue = nullptr;

    ChorusView chorusView;
    EchoView echoView;
    ReverbView reverbView;

    juce::Slider chorusRateKnob, chorusDepthKnob, chorusMixKnob;
    juce::Slider echoTimeKnob, echoFeedbackKnob, echoToneKnob, echoMixKnob;
    juce::Slider reverbSizeKnob, reverbDampingKnob, reverbMixKnob;
    juce::ComboBox echoDivisionCombo;
    juce::TextButton echoSyncButton { "SYNC" }, echoPingPongButton { "PING-PONG" };
    juce::Label chorusRateReadout, chorusDepthReadout, chorusMixReadout;
    juce::Label echoTimeReadout, echoFeedbackReadout, echoToneReadout, echoMixReadout;
    juce::Label reverbSizeReadout, reverbDampingReadout, reverbMixReadout;
    juce::Label echoHint;   // "repeats every ...": changes with the settings, so not in the backdrop

    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> divisionAttachment;

    bool chorusLit = false, echoLit = false, reverbLit = false;
    int syncShown = -1;
    std::unique_ptr<juce::ParameterAttachment> syncListener;   // TIME or the menu, as SYNC changes; last: destroyed first

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FxPage)
};
