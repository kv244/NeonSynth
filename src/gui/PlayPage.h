// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include "gui/Page.h"
#include "plugin/NeonSynthProcessor.h"
#include "gui/NeonStyle.h"
#include "gui/AdsrView.h"
#include "gui/PitchEnvView.h"
#include "gui/LfoView.h"
#include "gui/TouchControls.h"

/**
    The PLAY page: the ENVELOPE, FILTER and MODULATION panels, as they were in the
    editor until v1.13 (same places, same pixels), moved here from NeonSynthEditor.

    ENVELOPE (428, 356, 330 x 274): the shape and four knobs, AMP / FILTER tabs; the filter
    envelope is a second view and set of knobs in the same places, in magenta. v1.15.0: a third
    tab, PITCH (cyan), with the pitch envelope's picture and its AMOUNT and DECAY knobs.
    FILTER (770, 356, 182 x 274): ON, CUTOFF (with the LFO's green band under it), the mode,
    then RES DRIVE and ENV VEL.
    MODULATION (964, 360, 300 x 270, green, v1.9.0): the LFO (shape, SYNC, rate or note length,
    its picture, the PITCH / CUTOFF / AMP depths), then BEND, VIBRATO, GLIDE, LEGATO and the two
    controller bars.

    The envelope tab is view state kept with the session ("envelopeTab"), as before; so is
    MODULATION's (v1.16.2, "modTab"): LFO, or TOUCH with the aftertouch routes (TouchControls).
*/
class PlayPage : public Page
{
public:
    PlayPage (NeonSynthProcessor& processor, juce::AudioProcessorValueTreeState& apvts);
    ~PlayPage() override;

    void layoutPage() override;
    void paintPanels (juce::Graphics& g) override;
    void paintLabels (juce::Graphics& g) override;
    void refresh() override;
    void paint (juce::Graphics& g) override;   // the cutoff's LFO band

    /** Sets every readout from its parameter (on refresh, and once when made). */
    void updateReadouts();

    // The three panels, on the design grid.
    static inline const juce::Rectangle<int> envelopePanel { 428, 356, 330, 274 };
    static inline const juce::Rectangle<int> filterPanel   { 770, 356, 182, 274 };
    static inline const juce::Rectangle<int> modPanel      { 964, 360, 300, 270 };

private:
    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment   = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    static inline const juce::Identifier envTabPropertyId { "envelopeTab" };   // 0 = AMP, 1 = FILTER, 2 = PITCH
    static inline const juce::Identifier modTabPropertyId { "modTab" };        // 0 = LFO, 1 = TOUCH (v1.16.2)

    // Top of the filter panel's two knob rows; each knob's label sits 42 px below its top, the readout 56 px.
    static constexpr int filterKnobRow1 = 474, filterKnobRow2 = 550;
    // The MODULATION panel's two knob rows, from its top; labels and readouts as in the filter panel.
    static constexpr int modKnobRow1 = 100, modKnobRow2 = 184;

    // The cutoff slider's LFO band: a thin strip between the slider and the mode box (design coordinates).
    static inline const juce::Rectangle<int> cutoffBandArea { 780, 438, 162, 6 };

    /** Where the band and its tick are drawn, in design x; empty while LFO CUTOFF is 0. */
    struct CutoffBand
    {
        float low = 0.0f, high = 0.0f, now = 0.0f;
        bool  shown = false;
        bool operator!= (const CutoffBand& o) const noexcept
        {
            return shown != o.shown || low != o.low || high != o.high || now != o.now;
        }
    };

    /** How far the LFO swings the cutoff: CUTOFF's octaves either way around the cutoff, and
        where the LFO has it now. The voices add the filter envelope and velocity on top, so
        this is the LFO's share alone. */
    CutoffBand cutoffBandNow() const;

    /** 0: the amp envelope's view and knobs, 1: the filter envelope's, 2: the pitch envelope's, in the same places. */
    void setEnvTab (int tab);
    /** 0: the LFO's controls, 1: aftertouch's (TOUCH), in the same places. Message thread. */
    void setModTab (int tab);
    void updateFilterState (bool on);

    void setUpLinearSlider (juce::Slider& slider, juce::Colour colour);
    void setUpReadout (juce::Label& label, juce::Colour colour, juce::Justification justification);
    void setUpKnob (juce::Slider& knob, juce::Colour colour);

    NeonSynthProcessor& synthProcessor;
    juce::AudioProcessorValueTreeState& apvts;

    std::atomic<float>* attackValue = nullptr;
    std::atomic<float>* decayValue = nullptr;
    std::atomic<float>* sustainValue = nullptr;
    std::atomic<float>* releaseValue = nullptr;
    std::atomic<float>* cutoffValue = nullptr;
    std::atomic<float>* filterValue = nullptr;
    std::atomic<float>* filterResValue = nullptr;
    std::atomic<float>* filterDriveValue = nullptr;
    std::atomic<float>* filterEnvAmtValue = nullptr;
    std::atomic<float>* filterVelValue = nullptr;
    std::atomic<float>* filterAttackValue = nullptr;
    std::atomic<float>* filterDecayValue = nullptr;
    std::atomic<float>* filterSustainValue = nullptr;
    std::atomic<float>* filterReleaseValue = nullptr;
    std::atomic<float>* lfoShapeValue = nullptr;
    std::atomic<float>* lfoRateValue = nullptr;
    std::atomic<float>* lfoPitchValue = nullptr;
    std::atomic<float>* lfoCutoffValue = nullptr;
    std::atomic<float>* lfoAmpValue = nullptr;
    std::atomic<float>* bendRangeValue = nullptr;
    std::atomic<float>* vibratoValue = nullptr;
    std::atomic<float>* glideValue = nullptr;

    // Envelope
    AdsrView         adsrView, filterAdsrView;
    juce::Slider     attackKnob, decayKnob, sustainKnob, releaseKnob;
    juce::Label      attackReadout, decayReadout, sustainReadout, releaseReadout;
    std::array<std::unique_ptr<SliderAttachment>, 4> ampEnvKnobAttachments;
    juce::TextButton ampEnvButton { "AMP" }, filterEnvButton { "FILTER" };
    juce::Slider     filterAttackKnob, filterDecayKnob, filterSustainKnob, filterReleaseKnob;
    juce::Label      filterAttackReadout, filterDecayReadout, filterSustainReadout, filterReleaseReadout;
    std::array<std::unique_ptr<SliderAttachment>, 4> filterEnvKnobAttachments;
    // The pitch envelope, on the PITCH tab.
    PitchEnvView     pitchEnvView;
    juce::Slider     pitchAmountKnob, pitchDecayKnob;
    juce::Label      pitchAmountReadout, pitchDecayReadout;
    std::array<std::unique_ptr<SliderAttachment>, 2> pitchEnvKnobAttachments;
    juce::TextButton pitchEnvButton { "PITCH" };
    std::atomic<float>* pitchEnvAmountValue = nullptr;
    std::atomic<float>* pitchEnvDecayValue = nullptr;
    // v1.16.1: VEL -> AMP on the AMP tab (fifth in the row), VEL -> PITCH AMOUNT on the PITCH tab (third).
    juce::Slider     ampVelKnob, pitchVelKnob;
    juce::Label      ampVelReadout, pitchVelReadout;
    std::unique_ptr<SliderAttachment> ampVelAttachment, pitchVelAttachment;
    std::atomic<float>* ampVelValue = nullptr;
    std::atomic<float>* pitchVelValue = nullptr;
    int envTab = 0;   // which envelope the panel shows (see setEnvTab)
    /** The panel's colour for a tab: AMP amber, FILTER magenta, PITCH cyan. */
    static juce::Colour envColour (int tab) noexcept   { return tab == 1 ? neon::magenta : tab == 2 ? neon::cyan : neon::amber; }

    // Filter
    juce::Slider       cutoffSlider;
    juce::Label        cutoffReadout;
    juce::ToggleButton filterToggle;
    juce::ComboBox     filterModeCombo;
    juce::Slider       filterResKnob, filterDriveKnob, filterEnvAmtKnob, filterVelKnob;
    juce::Label        filterResReadout, filterDriveReadout, filterEnvAmtReadout, filterVelReadout;
    std::unique_ptr<SliderAttachment>   cutoffAttachment;
    std::unique_ptr<ButtonAttachment>   filterToggleAttachment;
    std::unique_ptr<ComboBoxAttachment> filterModeAttachment;
    std::array<std::unique_ptr<SliderAttachment>, 4> filterKnobAttachments;
    CutoffBand cutoffBand;   // as last drawn under the cutoff slider

    // Modulation
    LfoView          lfoView;
    ControllerBar    bendBar { true }, wheelBar { false };
    juce::ComboBox   lfoShapeCombo, lfoDivisionCombo;
    juce::TextButton lfoSyncButton { "SYNC" };
    juce::Slider     lfoRateSlider, lfoPitchKnob, lfoCutoffKnob, lfoAmpKnob, bendRangeKnob, vibratoKnob;
    juce::Label      lfoRateReadout, lfoPitchReadout, lfoCutoffReadout, lfoAmpReadout, bendRangeReadout, vibratoReadout;
    std::unique_ptr<ComboBoxAttachment> lfoShapeAttachment, lfoDivisionAttachment;
    std::unique_ptr<ButtonAttachment>   lfoSyncAttachment;
    std::unique_ptr<SliderAttachment>   lfoRateAttachment;
    std::array<std::unique_ptr<SliderAttachment>, 5> modKnobAttachments;
    // Glide and legato
    juce::Slider     glideKnob;
    juce::Label      glideReadout;
    juce::TextButton legatoButton { "LEGATO" };
    std::unique_ptr<SliderAttachment> glideAttachment;
    std::unique_ptr<ButtonAttachment> legatoAttachment;

    // v1.16.2: the TOUCH tab (aftertouch) and which of LFO / TOUCH is shown.
    TouchControls touch { *this, apvts };
    int modTab = 0;

    std::unique_ptr<juce::ParameterAttachment> lfoSyncListener;
    std::unique_ptr<juce::ParameterAttachment> filterEnabledListener;   // last: destroyed first

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PlayPage)
};
