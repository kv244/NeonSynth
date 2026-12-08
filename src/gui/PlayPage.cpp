// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

// The PLAY page: the ENVELOPE, FILTER and MODULATION panels' construction, layout,
// painting and readouts, moved here unchanged from NeonSynthEditor.cpp.

#include "gui/PlayPage.h"
#include "gui/CrtFrame.h"
#include "dsp/Modulation.h"   // the LFO's and the wheel's positions (NeonSynthProcessor::getModulation)

namespace
{
    constexpr float disabledAlpha = 0.4f;    // the filter's controls while the filter is off
}

PlayPage::PlayPage (NeonSynthProcessor& p, juce::AudioProcessorValueTreeState& state)
    : synthProcessor (p), apvts (state)
{
    attackValue  = apvts.getRawParameterValue ("attack");
    decayValue   = apvts.getRawParameterValue ("decay");
    sustainValue = apvts.getRawParameterValue ("sustain");
    releaseValue = apvts.getRawParameterValue ("release");
    cutoffValue  = apvts.getRawParameterValue ("cutoff");
    filterValue  = apvts.getRawParameterValue ("filterEnabled");
    filterResValue    = apvts.getRawParameterValue ("filterRes");
    filterDriveValue  = apvts.getRawParameterValue ("filterDrive");
    filterEnvAmtValue  = apvts.getRawParameterValue ("filterEnvAmt");
    filterVelValue     = apvts.getRawParameterValue ("filterVel");
    filterAttackValue  = apvts.getRawParameterValue ("filterAttack");
    filterDecayValue   = apvts.getRawParameterValue ("filterDecay");
    filterSustainValue = apvts.getRawParameterValue ("filterSustain");
    filterReleaseValue = apvts.getRawParameterValue ("filterRelease");
    lfoShapeValue  = apvts.getRawParameterValue ("lfoShape");
    lfoRateValue   = apvts.getRawParameterValue ("lfoRate");
    lfoPitchValue  = apvts.getRawParameterValue ("lfoPitch");
    lfoCutoffValue = apvts.getRawParameterValue ("lfoCutoff");
    lfoAmpValue    = apvts.getRawParameterValue ("lfoAmp");
    bendRangeValue = apvts.getRawParameterValue ("bendRange");
    vibratoValue   = apvts.getRawParameterValue ("vibrato");
    glideValue     = apvts.getRawParameterValue ("glide");

    // ── Envelope ─────────────────────────────────────────────────────────
    addAndMakeVisible (adsrView);
    adsrView.attach (apvts.getParameter ("attack"), apvts.getParameter ("decay"),
                     apvts.getParameter ("sustain"), apvts.getParameter ("release"));

    const std::pair<juce::Slider*, const char*> ampEnvKnobs[] = {
        { &attackKnob, "attack" }, { &decayKnob, "decay" }, { &sustainKnob, "sustain" }, { &releaseKnob, "release" } };
    for (size_t i = 0; i < std::size (ampEnvKnobs); ++i)
    {
        setUpKnob (*ampEnvKnobs[i].first, neon::amber);
        addAndMakeVisible (ampEnvKnobs[i].first);
        ampEnvKnobAttachments[i] = std::make_unique<SliderAttachment> (apvts, ampEnvKnobs[i].second, *ampEnvKnobs[i].first);
    }
    attackKnob.setTooltip ("Attack: how long each note takes to reach full level");
    decayKnob.setTooltip ("Decay: how long it then takes to fall to the sustain level");
    sustainKnob.setTooltip ("Sustain: the level a note holds while the key stays down");
    releaseKnob.setTooltip ("Release: how long a note takes to fade after the key is let go");
    for (auto* label : { &attackReadout, &decayReadout, &sustainReadout, &releaseReadout })
        setUpReadout (*label, neon::amber, juce::Justification::centred);

    // The filter envelope: a second view and set of knobs in the same places, in
    // magenta, shown instead of the amp envelope's by the FILTER tab. Two fixed sets rather
    // than one set re-bound on a tab change: each control stays attached to one parameter, so
    // host automation and undo gestures never land on the wrong one.
    addChildComponent (filterAdsrView);
    filterAdsrView.setAccent (neon::magenta);
    filterAdsrView.attach (apvts.getParameter ("filterAttack"), apvts.getParameter ("filterDecay"),
                           apvts.getParameter ("filterSustain"), apvts.getParameter ("filterRelease"));

    const std::pair<juce::Slider*, const char*> filterEnvKnobs[] = {
        { &filterAttackKnob, "filterAttack" }, { &filterDecayKnob, "filterDecay" },
        { &filterSustainKnob, "filterSustain" }, { &filterReleaseKnob, "filterRelease" } };
    for (size_t i = 0; i < std::size (filterEnvKnobs); ++i)
    {
        setUpKnob (*filterEnvKnobs[i].first, neon::magenta);
        addChildComponent (filterEnvKnobs[i].first);
        filterEnvKnobAttachments[i] = std::make_unique<SliderAttachment> (apvts, filterEnvKnobs[i].second, *filterEnvKnobs[i].first);
    }
    filterAttackKnob.setTooltip ("Filter attack: how long the filter envelope takes to rise to its peak");
    filterDecayKnob.setTooltip ("Filter decay: how long it then takes to fall to the sustain level");
    filterSustainKnob.setTooltip ("Filter sustain: where the filter envelope rests while the key is held");
    filterReleaseKnob.setTooltip ("Filter release: how long it takes to fall back after the key is let go");
    for (auto* label : { &filterAttackReadout, &filterDecayReadout, &filterSustainReadout, &filterReleaseReadout })
        setUpReadout (*label, neon::magenta, juce::Justification::centred);

    // The pitch envelope, a third view and pair of knobs in the same places, in cyan.
    pitchEnvAmountValue = apvts.getRawParameterValue ("pitchEnvAmount");
    pitchEnvDecayValue  = apvts.getRawParameterValue ("pitchEnvDecay");
    addChildComponent (pitchEnvView);
    pitchEnvView.attach (apvts.getParameter ("pitchEnvAmount"), apvts.getParameter ("pitchEnvDecay"));
    const std::pair<juce::Slider*, const char*> pitchEnvKnobs[] = { { &pitchAmountKnob, "pitchEnvAmount" }, { &pitchDecayKnob, "pitchEnvDecay" } };
    for (size_t i = 0; i < std::size (pitchEnvKnobs); ++i)
    {
        setUpKnob (*pitchEnvKnobs[i].first, neon::cyan);
        addChildComponent (pitchEnvKnobs[i].first);
        pitchEnvKnobAttachments[i] = std::make_unique<SliderAttachment> (apvts, pitchEnvKnobs[i].second, *pitchEnvKnobs[i].first);
    }
    // v1.16.1: VEL -> AMP (the AMP tab's fifth knob) and VEL -> PITCH AMOUNT (the PITCH tab's third).
    ampVelValue   = apvts.getRawParameterValue ("ampVel");
    pitchVelValue = apvts.getRawParameterValue ("pitchVel");
    setUpKnob (ampVelKnob, neon::amber);
    addChildComponent (ampVelKnob);
    ampVelAttachment = std::make_unique<SliderAttachment> (apvts, "ampVel", ampVelKnob);
    ampVelKnob.setDoubleClickReturnValue (true, 100.0);
    ampVelKnob.setTooltip ("VEL: how far a note's velocity moves its loudness. 100% is velocity as it always was; "
                           "0% makes every note equally loud");
    setUpKnob (pitchVelKnob, neon::cyan);
    addChildComponent (pitchVelKnob);
    pitchVelAttachment = std::make_unique<SliderAttachment> (apvts, "pitchVel", pitchVelKnob);
    pitchVelKnob.setDoubleClickReturnValue (true, 0.0);
    pitchVelKnob.setTooltip ("VEL: how many semitones a note's velocity adds to the PITCH AMOUNT, at full velocity. "
                             "Harder notes start higher; 0 is off");
    for (auto* label : { &ampVelReadout, &pitchVelReadout })
        setUpReadout (*label, neon::amber, juce::Justification::centred);
    pitchVelReadout.setColour (juce::Label::textColourId, neon::cyan);
    ampVelReadout.setVisible (false);   // setEnvTab() shows each with its tab

    pitchAmountKnob.setDoubleClickReturnValue (true, 0.0);
    pitchAmountKnob.setTooltip ("Pitch AMOUNT: how far above (+) or below (-) its pitch each note starts, up to 48 semitones; "
                                "it falls back over DECAY. 0 is off. A kick or a tom: +24 to +36 with a short DECAY");
    pitchDecayKnob.setTooltip ("Pitch DECAY: how long the pitch takes to fall back to the note, 1 ms to 5 s. "
                               "A new note starts it again; a LEGATO or SLIDE note lets it carry on");
    for (auto* label : { &pitchAmountReadout, &pitchDecayReadout })
        setUpReadout (*label, neon::cyan, juce::Justification::centred);

    // AMP / FILTER / PITCH: which envelope the panel shows (all always run).
    for (auto [button, colour] : { std::pair { &ampEnvButton, neon::amber }, std::pair { &filterEnvButton, neon::magenta },
                                   std::pair { &pitchEnvButton, neon::cyan } })
    {
        button->setClickingTogglesState (true);
        button->setRadioGroupId (2);
        button->setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
        button->setColour (juce::TextButton::buttonOnColourId, colour.withAlpha (0.25f));
        button->setColour (juce::TextButton::textColourOffId,  colour.withAlpha (0.55f));
        button->setColour (juce::TextButton::textColourOnId,   colour);
        button->setColour (juce::ComboBox::outlineColourId,    colour.withAlpha (0.5f));
        addAndMakeVisible (button);
    }
    ampEnvButton.setConnectedEdges (juce::Button::ConnectedOnRight);
    filterEnvButton.setConnectedEdges (juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
    pitchEnvButton.setConnectedEdges (juce::Button::ConnectedOnLeft);
    ampEnvButton.setTooltip ("Show the amp envelope: how the loudness of each note rises and falls");
    filterEnvButton.setTooltip ("Show the filter envelope: how the cutoff moves during each note (how far: ENV in FILTER)");
    ampEnvButton.onClick    = [this] { if (ampEnvButton.getToggleState())    setEnvTab (0); };
    filterEnvButton.onClick = [this] { if (filterEnvButton.getToggleState()) setEnvTab (1); };
    pitchEnvButton.setTooltip ("Show the pitch envelope: how far each note's pitch starts away and how fast it falls back");
    pitchEnvButton.onClick  = [this] { if (pitchEnvButton.getToggleState())  setEnvTab (2); };

    // ── Filter ───────────────────────────────────────────────────────────
    setUpLinearSlider (cutoffSlider, neon::magenta);
    cutoffSlider.setTooltip ("Cutoff: where the filter starts to work. In low-pass, lower values sound darker");
    cutoffAttachment = std::make_unique<SliderAttachment> (apvts, "cutoff", cutoffSlider);
    setUpReadout (cutoffReadout, neon::magenta, juce::Justification::centredRight);

    addAndMakeVisible (filterToggle);
    filterToggle.setButtonText ("ON");
    filterToggle.setColour (juce::ToggleButton::textColourId,         neon::magenta);
    filterToggle.setColour (juce::ToggleButton::tickColourId,         neon::magenta);
    filterToggle.setColour (juce::ToggleButton::tickDisabledColourId, neon::magenta.withAlpha (0.3f));
    filterToggle.setTooltip ("Filter on or off. Off bypasses the drive and the filter together");
    filterToggleAttachment = std::make_unique<ButtonAttachment> (apvts, "filterEnabled", filterToggle);

    // Follows clicks and host automation alike; callbacks arrive on the message thread.
    filterEnabledListener = std::make_unique<juce::ParameterAttachment> (
        *apvts.getParameter ("filterEnabled"),
        [this] (float value) { updateFilterState (value >= 0.5f); });
    // Mode, resonance and drive
    addAndMakeVisible (filterModeCombo);
    filterModeCombo.addItemList ({ "Low-pass", "High-pass", "Band-pass", "Notch" }, 1);   // same order as the parameter
    filterModeCombo.setTooltip ("Filter mode: which part of the spectrum the filter keeps. Low-pass keeps the lows, "
                                "high-pass the highs, band-pass a band around the cutoff, notch everything but it");
    for (auto id : { juce::ComboBox::outlineColourId, juce::ComboBox::textColourId, juce::ComboBox::arrowColourId })
        filterModeCombo.setColour (id, neon::magenta);
    filterModeAttachment = std::make_unique<ComboBoxAttachment> (apvts, "filterMode", filterModeCombo);

    const std::pair<juce::Slider*, const char*> filterKnobs[] = {
        { &filterResKnob, "filterRes" }, { &filterDriveKnob, "filterDrive" }, { &filterEnvAmtKnob, "filterEnvAmt" }, { &filterVelKnob, "filterVel" } };
    for (size_t i = 0; i < std::size (filterKnobs); ++i)
    {
        setUpKnob (*filterKnobs[i].first, neon::magenta);
        addAndMakeVisible (filterKnobs[i].first);
        filterKnobAttachments[i] = std::make_unique<SliderAttachment> (apvts, filterKnobs[i].second, *filterKnobs[i].first);
    }
    filterResKnob.setTooltip ("Resonance: boosts the frequencies at the cutoff. From about 98% the filter rings on its own, "
                              "a sine at the cutoff that follows the envelope");
    filterDriveKnob.setTooltip ("Drive: soft-clips the sound before the filter, so its new harmonics meet the resonance. "
                                "Loud peaks stay where they are; quieter parts come up");
    filterEnvAmtKnob.setTooltip ("Envelope amount: how far the filter envelope moves the cutoff, in octaves. "
                                 "Below 0 it moves it down");
    filterVelKnob.setTooltip ("Velocity: how far harder notes raise the cutoff, in octaves at full velocity");
    for (auto* label : { &filterResReadout, &filterDriveReadout, &filterEnvAmtReadout, &filterVelReadout })
        setUpReadout (*label, neon::magenta, juce::Justification::centred);

    filterEnabledListener->sendInitialUpdate();

    // ── Modulation ──────────────────────────────────────────────
    // Its own hue, green, for everything that moves the sound over time.
    addAndMakeVisible (lfoView);
    addAndMakeVisible (bendBar);
    addAndMakeVisible (wheelBar);
    bendBar.setTooltip ("Where the pitch bend is now (from any MIDI keyboard or controller)");
    wheelBar.setTooltip ("Where the mod wheel is now (from any MIDI keyboard or controller)");

    for (auto* combo : { &lfoShapeCombo, &lfoDivisionCombo })
    {
        for (auto id : { juce::ComboBox::outlineColourId, juce::ComboBox::textColourId, juce::ComboBox::arrowColourId })
            combo->setColour (id, neon::green);
        addAndMakeVisible (combo);
    }
    lfoShapeCombo.addItemList ({ "Sine", "Triangle", "Square", "Saw", "Random" }, 1);   // same order as the parameter
    lfoDivisionCombo.addItemList ({ "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/8T", "1/16T" }, 1);
    lfoShapeCombo.setTooltip ("LFO shape. Random holds a new random level each cycle");
    lfoDivisionCombo.setTooltip ("LFO cycle as a note length, at the host's tempo (or TEMPO in the Standalone). "
                                 "With the host playing it lines up with the bar");
    lfoShapeAttachment    = std::make_unique<ComboBoxAttachment> (apvts, "lfoShape",    lfoShapeCombo);
    lfoDivisionAttachment = std::make_unique<ComboBoxAttachment> (apvts, "lfoDivision", lfoDivisionCombo);

    // SYNC and LEGATO: latching buttons like the sequencer's.
    for (auto* button : { &lfoSyncButton, &legatoButton })
    {
        button->setClickingTogglesState (true);
        button->setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
        button->setColour (juce::TextButton::buttonOnColourId, neon::green.withAlpha (0.30f));
        button->setColour (juce::TextButton::textColourOffId,  neon::green.withAlpha (0.55f));
        button->setColour (juce::TextButton::textColourOnId,   neon::green);
        button->setColour (juce::ComboBox::outlineColourId,    neon::green.withAlpha (0.6f));
        addAndMakeVisible (button);
    }
    lfoSyncButton.setTooltip ("Set the LFO's rate as a note length that follows the tempo, instead of in Hz");
    lfoSyncAttachment = std::make_unique<ButtonAttachment> (apvts, "lfoSync", lfoSyncButton);

    setUpLinearSlider (lfoRateSlider, neon::green);
    lfoRateSlider.setTooltip ("LFO rate in cycles per second");
    lfoRateAttachment = std::make_unique<SliderAttachment> (apvts, "lfoRate", lfoRateSlider);
    setUpReadout (lfoRateReadout, neon::green, juce::Justification::centredRight);

    const std::pair<juce::Slider*, const char*> modKnobs[] = {
        { &lfoPitchKnob, "lfoPitch" }, { &lfoCutoffKnob, "lfoCutoff" }, { &lfoAmpKnob, "lfoAmp" },
        { &bendRangeKnob, "bendRange" }, { &vibratoKnob, "vibrato" } };
    for (size_t i = 0; i < std::size (modKnobs); ++i)
    {
        setUpKnob (*modKnobs[i].first, neon::green);
        addAndMakeVisible (modKnobs[i].first);
        modKnobAttachments[i] = std::make_unique<SliderAttachment> (apvts, modKnobs[i].second, *modKnobs[i].first);
    }
    lfoPitchKnob.setTooltip ("LFO to pitch: how far the LFO bends every voice, in semitones (vibrato, sirens)");
    lfoCutoffKnob.setTooltip ("LFO to cutoff: how far the LFO sweeps the filter, in octaves either way (wah, wobble). "
                              "The green band under CUTOFF shows the sweep");
    lfoAmpKnob.setTooltip ("LFO to amp: tremolo depth. The LFO only ever turns the level down");
    bendRangeKnob.setTooltip ("Pitch bend range: how far the pitch bend wheel bends, in semitones each way");
    vibratoKnob.setTooltip ("Vibrato: how deep the mod wheel's vibrato is at the top of its travel, in cents");
    for (auto* label : { &lfoPitchReadout, &lfoCutoffReadout, &lfoAmpReadout, &bendRangeReadout, &vibratoReadout })
        setUpReadout (*label, neon::green, juce::Justification::centred);

    // GLIDE and LEGATO, beside the other pitch controls.
    setUpKnob (glideKnob, neon::green);
    glideKnob.setTooltip ("Glide: how long each voice takes to slide to a new note (0 = jump straight there)");
    addAndMakeVisible (glideKnob);
    glideAttachment = std::make_unique<SliderAttachment> (apvts, "glide", glideKnob);
    setUpReadout (glideReadout, neon::green, juce::Justification::centred);

    legatoButton.setTooltip ("Legato (with the voice limit at MONO): a key pressed while another is held glides to "
                             "the new note without restarting the envelopes; letting it go returns to the key still held. With more voices it does nothing");
    legatoAttachment = std::make_unique<ButtonAttachment> (apvts, "legato", legatoButton);

    // SYNC swaps the rate slider (Hz) for the note length, in the same place.
    lfoSyncListener = std::make_unique<juce::ParameterAttachment> (
        *apvts.getParameter ("lfoSync"),
        [this] (float value)
        {
            const bool sync = value >= 0.5f;
            lfoRateSlider.setVisible (modTab == 0 && ! sync);   // never on the TOUCH tab, over PRESSURE
            lfoDivisionCombo.setVisible (modTab == 0 && sync);
        });
    lfoSyncListener->sendInitialUpdate();

    // Component IDs: a control attached to a parameter carries that parameter's ID (EditorTests
    // finds everything by these IDs alone).
    const std::pair<juce::Component*, const char*> ids[] = {
        { &attackKnob, "attack" }, { &decayKnob, "decay" }, { &sustainKnob, "sustain" }, { &releaseKnob, "release" },
        { &cutoffSlider, "cutoff" }, { &filterToggle, "filterEnabled" },
        { &filterModeCombo, "filterMode" }, { &filterResKnob, "filterRes" }, { &filterDriveKnob, "filterDrive" },
        { &filterEnvAmtKnob, "filterEnvAmt" }, { &filterVelKnob, "filterVel" },
        { &filterAttackKnob, "filterAttack" }, { &filterDecayKnob, "filterDecay" },
        { &filterSustainKnob, "filterSustain" }, { &filterReleaseKnob, "filterRelease" },
        { &lfoShapeCombo, "lfoShape" }, { &lfoSyncButton, "lfoSync" }, { &lfoRateSlider, "lfoRate" },
        { &lfoDivisionCombo, "lfoDivision" }, { &lfoPitchKnob, "lfoPitch" }, { &lfoCutoffKnob, "lfoCutoff" },
        { &lfoAmpKnob, "lfoAmp" }, { &bendRangeKnob, "bendRange" }, { &vibratoKnob, "vibrato" },
        { &lfoView, "lfoView" }, { &bendBar, "bendBar" }, { &wheelBar, "wheelBar" },
        { &adsrView, "adsrView" }, { &filterAdsrView, "filterAdsrView" },
        { &ampEnvButton, "ampEnvButton" }, { &filterEnvButton, "filterEnvButton" },
        { &pitchEnvButton, "pitchEnvButton" }, { &pitchEnvView, "pitchEnvView" },
        { &pitchAmountKnob, "pitchEnvAmount" }, { &pitchDecayKnob, "pitchEnvDecay" },
        { &ampVelKnob, "ampVel" }, { &pitchVelKnob, "pitchVel" },
        { &glideKnob, "glide" }, { &legatoButton, "legato" } };
    for (const auto& [component, id] : ids)
        component->setComponentID (id);

    // Every readout is 12 px or more at 100%.
    for (auto* label : { &attackReadout, &decayReadout, &sustainReadout, &releaseReadout,
                         &filterAttackReadout, &filterDecayReadout, &filterSustainReadout, &filterReleaseReadout,
                         &pitchAmountReadout, &pitchDecayReadout, &ampVelReadout, &pitchVelReadout,
                         &cutoffReadout, &filterResReadout, &filterDriveReadout, &filterEnvAmtReadout, &filterVelReadout,
                         &lfoRateReadout, &lfoPitchReadout, &lfoCutoffReadout, &lfoAmpReadout, &bendRangeReadout, &vibratoReadout, &glideReadout })
        label->setFont (neon::font (12.0f));

    // The chosen envelope tab is GUI state, saved with the plugin's state but not automatable.
    setEnvTab ((int) apvts.state.getProperty (envTabPropertyId, 0));
    touch.onTabChosen = [this] (int tab) { setModTab (tab); };
    setModTab ((int) apvts.state.getProperty (modTabPropertyId, 0));
    updateReadouts();
}

PlayPage::~PlayPage() = default;

void PlayPage::setUpKnob (juce::Slider& knob, juce::Colour colour)
{
    knob.setSliderStyle (juce::Slider::Rotary);
    knob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    knob.setColour (juce::Slider::rotarySliderFillColourId,    colour);
    knob.setColour (juce::Slider::rotarySliderOutlineColourId, colour.withAlpha (0.3f));
    knob.setColour (juce::Slider::thumbColourId,               colour);
}

void PlayPage::setUpLinearSlider (juce::Slider& slider, juce::Colour colour)
{
    slider.setSliderStyle (juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::thumbColourId,      colour);
    slider.setColour (juce::Slider::trackColourId,      colour.withAlpha (0.3f));
    slider.setColour (juce::Slider::backgroundColourId, juce::Colours::black);
    addAndMakeVisible (slider);
}

void PlayPage::setUpReadout (juce::Label& label, juce::Colour colour, juce::Justification justification)
{
    label.setColour (juce::Label::textColourId, colour);
    label.setJustificationType (justification);
    label.setInterceptsMouseClicks (false, false);
    label.setBorderSize ({});
    addAndMakeVisible (label);
}

void PlayPage::layoutPage()
{
    // Envelope: AMP / FILTER / PITCH tabs in the header (AMP and FILTER 52 px further left,
    // to make room), then the view and knobs (each tab's in the same places).
    place (ampEnvButton, { 578, 363, 52, 22 });
    place (filterEnvButton, { 630, 363, 60, 22 });
    place (pitchEnvButton, { 690, 363, 52, 22 });
    place (adsrView, { 444, 392, 298, 116 });
    place (filterAdsrView, { 444, 392, 298, 116 });
    place (pitchEnvView, { 444, 392, 298, 116 });
    // The envelope row is five columns, 60 px apart (56 wide): the four envelope knobs, and on
    // the AMP tab the fifth, VEL. PITCH's three: AMOUNT, DECAY, then VEL.
    place (pitchAmountKnob, { 444, 516, 56, 52 });
    place (pitchDecayKnob, { 504, 516, 56, 52 });
    place (pitchVelKnob, { 564, 516, 56, 52 });
    place (pitchAmountReadout, { 444, 588, 56, 14 });
    place (pitchDecayReadout, { 504, 588, 56, 14 });
    place (pitchVelReadout, { 564, 588, 56, 14 });
    place (ampVelKnob, { 684, 516, 56, 52 });
    place (ampVelReadout, { 684, 588, 56, 14 });
    juce::Slider* knobs[] = { &attackKnob, &decayKnob, &sustainKnob, &releaseKnob };
    juce::Label*  reads[] = { &attackReadout, &decayReadout, &sustainReadout, &releaseReadout };
    juce::Slider* filterKnobs[] = { &filterAttackKnob, &filterDecayKnob, &filterSustainKnob, &filterReleaseKnob };
    juce::Label*  filterReads[] = { &filterAttackReadout, &filterDecayReadout, &filterSustainReadout, &filterReleaseReadout };
    for (int i = 0; i < 4; ++i)
    {
        place (*knobs[i], { 444 + 60 * i, 516, 56, 52 });
        place (*reads[i], { 444 + 60 * i, 588, 56, 14 });
        filterKnobs[i]->setBounds (knobs[i]->getBounds());
        filterReads[i]->setBounds (reads[i]->getBounds());
    }

    // Filter: ON, cutoff, mode, then two rows of knobs (RES DRIVE, ENV VEL) with their labels and readouts.
    place (filterToggle, { 872, 362, 64, 26 });
    place (cutoffReadout, { 856, 394, 80, 16 });
    place (cutoffSlider, { 786, 412, 150, 26 });
    place (filterModeCombo, { 786, 444, 150, 24 });
    place (filterResKnob, { 786, filterKnobRow1, 70, 42 });
    place (filterDriveKnob, { 866, filterKnobRow1, 70, 42 });
    place (filterResReadout, { 786, filterKnobRow1 + 56, 70, 14 });
    place (filterDriveReadout, { 866, filterKnobRow1 + 56, 70, 14 });
    place (filterEnvAmtKnob, { 786, filterKnobRow2, 70, 42 });
    place (filterVelKnob, { 866, filterKnobRow2, 70, 42 });
    place (filterEnvAmtReadout, { 786, filterKnobRow2 + 56, 70, 14 });
    place (filterVelReadout, { 866, filterKnobRow2 + 56, 70, 14 });

    // MODULATION panel (the bottom of the right-hand column): a label column (980), a control
    // column (1022 to 1172) and a readout column (1176 to 1248); then the LFO picture beside
    // the three depth knobs, then the two wheels.
    const int m = modPanel.getY();
    place (lfoShapeCombo, { 1022, m + 36, 150, 24 });
    place (lfoSyncButton, { 1176, m + 36, 72, 24 });
    place (lfoRateSlider, { 1022, m + 64, 150, 26 });
    place (lfoDivisionCombo, { 1022, m + 65, 150, 24 });
    place (lfoRateReadout, { 1176, m + 69, 72, 16 });
    place (lfoView, { 980, m + modKnobRow1, 84, 70 });
    juce::Slider* depthKnobs[] = { &lfoPitchKnob, &lfoCutoffKnob, &lfoAmpKnob };
    juce::Label*  depthReads[] = { &lfoPitchReadout, &lfoCutoffReadout, &lfoAmpReadout };
    for (int i = 0; i < 3; ++i)
    {
        place (*depthKnobs[i], { 1068 + 60 * i, m + modKnobRow1, 60, 42 });
        place (*depthReads[i], { 1068 + 60 * i, m + modKnobRow1 + 56, 60, 14 });
    }
    // Row 2: the three pitch knobs, then LEGATO above the two controller bars.
    place (bendRangeKnob, { 980, m + modKnobRow2, 56, 42 });
    place (bendRangeReadout, { 980, m + modKnobRow2 + 56, 56, 14 });
    place (vibratoKnob, { 1036, m + modKnobRow2, 56, 42 });
    place (vibratoReadout, { 1036, m + modKnobRow2 + 56, 56, 14 });
    place (glideKnob, { 1092, m + modKnobRow2, 56, 42 });
    place (glideReadout, { 1092, m + modKnobRow2 + 56, 56, 14 });
    place (legatoButton, { 1156, m + modKnobRow2, 92, 22 });
    place (bendBar, { 1156, m + modKnobRow2 + 30, 92, 10 });
    place (wheelBar, { 1156, m + modKnobRow2 + 56, 92, 10 });
    touch.layout (area.getPosition());   // the LFO / TOUCH tabs, and TOUCH's controls in the LFO's places
}

void PlayPage::paintPanels (juce::Graphics& g)
{
    namespace frame = neon::crt::frame;
    frame::drawSection (g, envelopePanel.toFloat(), envColour (envTab), 30.0f);   // the tab's colour
    frame::drawSection (g, filterPanel.toFloat(), neon::magenta, 30.0f);
    frame::drawSection (g, modPanel.toFloat(), neon::green, 30.0f);
}

void PlayPage::paintLabels (juce::Graphics& g)
{
    namespace frame = neon::crt::frame;
    const auto title = [&g] (const char* text, juce::Colour colour, int x, int y, int w)
    {
        frame::drawTitle (g, text, juce::Rectangle<int> (x, y, w, 18).toFloat(), colour);
    };
    const auto label = [&g] (const char* text, juce::Colour colour, int x, int y, int w, int h, juce::Justification j = juce::Justification::left)
    {
        frame::drawLabel (g, text, juce::Rectangle<int> (x, y, w, h).toFloat(), colour, j);
    };

    // Envelope: the knob names take the colour of the envelope shown
    title ("ENVELOPE", envColour (envTab), 444, 366, 130);   // in the tab's colour, like its panel (130 wide: the tabs start at 578)
    if (envTab == 2)
    {
        label ("AMOUNT", neon::cyan, 444, 572, 56, 14, juce::Justification::centred);
        label ("DECAY", neon::cyan, 504, 572, 56, 14, juce::Justification::centred);
        label ("VEL", neon::cyan, 564, 572, 56, 14, juce::Justification::centred);
        int y = 528;
        for (const auto* line : { "starts AMOUNT away,", "falls over DECAY,", "VEL adds to it" })
        {
            frame::drawHint (g, line, juce::Rectangle<int> (626, y, 116, 14).toFloat());
            y += 16;
        }
    }
    else
    {
        const char* names[] = { "ATTACK", "DECAY", "SUSTAIN", "RELEASE" };
        for (int i = 0; i < 4; ++i)
            label (names[i], envColour (envTab), 444 + 60 * i, 572, 56, 14, juce::Justification::centred);
        if (envTab == 0)
            label ("VEL", neon::amber, 684, 572, 56, 14, juce::Justification::centred);
    }

    // Filter
    title ("FILTER", neon::magenta, 786, 366, 82);
    label ("CUTOFF", neon::magenta, 786, 394, 66, 16);
    label ("RES",   neon::magenta, 786, filterKnobRow1 + 42, 70, 14, juce::Justification::centred);
    label ("DRIVE", neon::magenta, 866, filterKnobRow1 + 42, 70, 14, juce::Justification::centred);
    label ("ENV",   neon::magenta, 786, filterKnobRow2 + 42, 70, 14, juce::Justification::centred);
    label ("VEL",   neon::magenta, 866, filterKnobRow2 + 42, 70, 14, juce::Justification::centred);

    // Modulation
    const int m = modPanel.getY();
    title ("MODULATION", neon::green, 980, m + 10, 268);
    if (modTab == 0)
    {
        label ("LFO",  neon::green, 980, m + 39, 40, 18);
        label ("RATE", neon::green, 980, m + 69, 40, 16);
        const char* depthNames[] = { "PITCH", "CUTOFF", "AMP" };
        for (int i = 0; i < 3; ++i)
            label (depthNames[i], neon::green, 1068 + 60 * i, m + modKnobRow1 + 42, 60, 14, juce::Justification::centred);
    }
    touch.paintLabels (g, m);   // TOUCH's hint and names in their place
    label ("BEND",    neon::green, 980,  m + modKnobRow2 + 42, 56, 14, juce::Justification::centred);
    label ("VIBRATO", neon::green, 1036, m + modKnobRow2 + 42, 56, 14, juce::Justification::centred);
    label ("GLIDE",   neon::green, 1092, m + modKnobRow2 + 42, 56, 14, juce::Justification::centred);
    frame::drawHint (g, "pitch bend", { 1156.0f, (float) (m + modKnobRow2 + 40), 92.0f, 14.0f }, juce::Justification::centred);
    frame::drawHint (g, "mod wheel",  { 1156.0f, (float) (m + modKnobRow2 + 66), 92.0f, 14.0f }, juce::Justification::centred);
}

PlayPage::CutoffBand PlayPage::cutoffBandNow() const
{
    CutoffBand band;
    const float octaves = lfoCutoffValue->load();
    if (octaves == 0.0f || cutoffSlider.getWidth() <= 0)
        return band;

    const auto range = cutoffSlider.getRange();
    const float sliderX = (float) designBounds (cutoffSlider).getX();
    const auto xFor = [this, range, sliderX] (double hz)
    {
        return sliderX + cutoffSlider.getPositionOfValue (range.clipValue (hz));
    };
    const double cutoff = cutoffValue->load(), swing = std::exp2 (std::abs ((double) octaves));
    band.shown = true;
    band.low   = xFor (cutoff / swing);
    band.high  = xFor (cutoff * swing);
    band.now   = xFor (cutoff * std::exp2 ((double) (octaves * synthProcessor.getModulation().getLfoValue())));
    return band;
}

void PlayPage::paint (juce::Graphics& g)
{
    if (! cutoffBand.shown)
        return;
    g.addTransform (juce::AffineTransform::translation ((float) -area.getX(), (float) -area.getY()));   // drawn in design coordinates
    const float alpha = filterValue->load() >= 0.5f ? 1.0f : 0.4f;   // dimmed with the filter, like the slider
    const auto band = cutoffBandArea.toFloat();
    const float left = juce::jlimit (band.getX(), band.getRight(), cutoffBand.low);
    const float right = juce::jlimit (band.getX(), band.getRight(), cutoffBand.high);
    g.setColour (neon::green.withAlpha (0.55f * alpha));
    g.fillRoundedRectangle (left, band.getY() + 1.5f, juce::jmax (2.0f, right - left), 3.0f, 1.5f);
    g.setColour (neon::green.withAlpha (alpha));
    g.fillRect (juce::jlimit (band.getX(), band.getRight() - 2.0f, cutoffBand.now - 1.0f), band.getY(), 2.0f, band.getHeight());
}

void PlayPage::refresh()
{
    const auto& voices = synthProcessor.getVoiceViews();
    adsrView.update (attackValue->load(), decayValue->load(), sustainValue->load(), releaseValue->load(), &voices);
    filterAdsrView.update (filterAttackValue->load(), filterDecayValue->load(), filterSustainValue->load(),
                           filterReleaseValue->load(), nullptr);   // no voice dots: the voices report the amp envelope only
    pitchEnvView.update (pitchEnvAmountValue->load(), pitchEnvDecayValue->load());

    const auto& modulation = synthProcessor.getModulation();
    const bool lfoActive = lfoPitchValue->load() != 0.0f || lfoCutoffValue->load() != 0.0f || lfoAmpValue->load() != 0.0f;
    lfoView.update ((Lfo::Shape) juce::jlimit (0, 4, juce::roundToInt (lfoShapeValue->load())),
                    modulation.getLfoPhase(), modulation.getLfoValue(), lfoActive);
    bendBar.update (modulation.getBendPosition());
    wheelBar.update (modulation.getWheelPosition());
    touch.refresh (modulation.getPressurePosition());
    if (const auto band = cutoffBandNow(); band != cutoffBand)
    {
        cutoffBand = band;
        repaint (cutoffBandArea - area.getPosition());
    }
    updateReadouts();
}

void PlayPage::updateFilterState (bool on)
{
    for (juce::Component* c : { static_cast<juce::Component*> (&cutoffSlider), static_cast<juce::Component*> (&filterModeCombo),
                                static_cast<juce::Component*> (&filterResKnob), static_cast<juce::Component*> (&filterDriveKnob),
                                static_cast<juce::Component*> (&filterEnvAmtKnob), static_cast<juce::Component*> (&filterVelKnob) })
    {
        c->setEnabled (on);
        c->setAlpha (on ? 1.0f : disabledAlpha);
    }
    for (auto* label : { &cutoffReadout, &filterResReadout, &filterDriveReadout, &filterEnvAmtReadout, &filterVelReadout })
        label->setAlpha (on ? 1.0f : disabledAlpha);
}

void PlayPage::setEnvTab (int tab)
{
    tab = juce::jlimit (0, 2, tab);
    const bool amp = tab == 0, filter = tab == 1, pitch = tab == 2;
    for (juce::Component* c : { static_cast<juce::Component*> (&adsrView), static_cast<juce::Component*> (&attackKnob), static_cast<juce::Component*> (&decayKnob),
                                static_cast<juce::Component*> (&sustainKnob), static_cast<juce::Component*> (&releaseKnob),
                                static_cast<juce::Component*> (&attackReadout), static_cast<juce::Component*> (&decayReadout),
                                static_cast<juce::Component*> (&sustainReadout), static_cast<juce::Component*> (&releaseReadout),
                                static_cast<juce::Component*> (&ampVelKnob), static_cast<juce::Component*> (&ampVelReadout) })
        c->setVisible (amp);
    for (juce::Component* c : { static_cast<juce::Component*> (&filterAdsrView), static_cast<juce::Component*> (&filterAttackKnob), static_cast<juce::Component*> (&filterDecayKnob),
                                static_cast<juce::Component*> (&filterSustainKnob), static_cast<juce::Component*> (&filterReleaseKnob),
                                static_cast<juce::Component*> (&filterAttackReadout), static_cast<juce::Component*> (&filterDecayReadout),
                                static_cast<juce::Component*> (&filterSustainReadout), static_cast<juce::Component*> (&filterReleaseReadout) })
        c->setVisible (filter);
    for (juce::Component* c : { static_cast<juce::Component*> (&pitchEnvView), static_cast<juce::Component*> (&pitchAmountKnob),
                                static_cast<juce::Component*> (&pitchDecayKnob), static_cast<juce::Component*> (&pitchAmountReadout),
                                static_cast<juce::Component*> (&pitchDecayReadout),
                                static_cast<juce::Component*> (&pitchVelKnob), static_cast<juce::Component*> (&pitchVelReadout) })
        c->setVisible (pitch);
    ampEnvButton.setToggleState (amp, juce::dontSendNotification);
    filterEnvButton.setToggleState (filter, juce::dontSendNotification);
    pitchEnvButton.setToggleState (pitch, juce::dontSendNotification);
    apvts.state.setProperty (envTabPropertyId, tab, nullptr);
    if (std::exchange (envTab, tab) != tab)
        backdropChanged (envelopePanel.expanded (4));   // the knob names and the panel's glow change colour
}

void PlayPage::setModTab (int tab)
{
    tab = juce::jlimit (0, 1, tab);
    const bool lfo = tab == 0, sync = apvts.getRawParameterValue ("lfoSync")->load() >= 0.5f;
    for (juce::Component* c : { static_cast<juce::Component*> (&lfoShapeCombo), static_cast<juce::Component*> (&lfoSyncButton),
                                static_cast<juce::Component*> (&lfoRateReadout), static_cast<juce::Component*> (&lfoView),
                                static_cast<juce::Component*> (&lfoPitchKnob), static_cast<juce::Component*> (&lfoCutoffKnob),
                                static_cast<juce::Component*> (&lfoAmpKnob), static_cast<juce::Component*> (&lfoPitchReadout),
                                static_cast<juce::Component*> (&lfoCutoffReadout), static_cast<juce::Component*> (&lfoAmpReadout) })
        c->setVisible (lfo);
    lfoRateSlider.setVisible (lfo && ! sync);
    lfoDivisionCombo.setVisible (lfo && sync);
    apvts.state.setProperty (modTabPropertyId, tab, nullptr);
    const bool changed = std::exchange (modTab, tab) != tab;
    touch.showTab (tab);
    if (changed)
        backdropChanged (modPanel.expanded (4));   // the painted names are the tab's
}

void PlayPage::updateReadouts()
{
    const auto set = [] (juce::Label& label, const juce::String& text)
    {
        label.setText (text, juce::dontSendNotification);   // repaints only if the text changed
    };

    set (attackReadout,  neon::formatTime (attackValue->load()));
    set (decayReadout,   neon::formatTime (decayValue->load()));
    set (sustainReadout, juce::String (juce::roundToInt (sustainValue->load() * 100.0f)) + "%");
    set (releaseReadout, neon::formatTime (releaseValue->load()));
    set (cutoffReadout,  neon::formatHz (cutoffValue->load()));
    set (filterResReadout,   juce::String (juce::roundToInt (filterResValue->load())) + "%");
    set (filterDriveReadout, juce::String (juce::roundToInt (filterDriveValue->load())) + "%");
    // Rounded first, so a value a hair either side of 0 reads "0.00 oct" and not "-0.00 oct".
    const float envOctaves = (float) juce::roundToInt (filterEnvAmtValue->load() * 100.0f) / 100.0f;
    set (filterEnvAmtReadout, (envOctaves > 0.0f ? "+" : "") + juce::String (envOctaves, 2) + " oct");
    set (filterVelReadout,    juce::String (filterVelValue->load(), 2) + " oct");
    set (filterAttackReadout,  neon::formatTime (filterAttackValue->load()));
    set (filterDecayReadout,   neon::formatTime (filterDecayValue->load()));
    set (filterSustainReadout, juce::String (juce::roundToInt (filterSustainValue->load() * 100.0f)) + "%");
    set (filterReleaseReadout, neon::formatTime (filterReleaseValue->load()));
    const float pitchSt = (float) juce::roundToInt (pitchEnvAmountValue->load() * 10.0f) / 10.0f;
    set (pitchAmountReadout, (pitchSt > 0.0f ? "+" : "") + juce::String (pitchSt, std::abs (pitchSt - std::round (pitchSt)) < 0.05f ? 0 : 1) + " st");
    set (pitchDecayReadout, neon::formatTime (pitchEnvDecayValue->load() * 0.001f));
    set (ampVelReadout, juce::String (juce::roundToInt (ampVelValue->load())) + "%");
    const float pitchVelSt = (float) juce::roundToInt (pitchVelValue->load() * 10.0f) / 10.0f;
    set (pitchVelReadout, (pitchVelSt > 0.0f ? "+" : "") + juce::String (pitchVelSt, 1) + " st");

    // Modulation. Signed values are rounded first, so a hair either side of 0 reads "0.00", not "-0.00".
    const auto signedText = [] (float v, const char* unit)
    {
        const float rounded = (float) juce::roundToInt (v * 100.0f) / 100.0f;
        return (rounded > 0.0f ? "+" : "") + juce::String (rounded, 2) + unit;
    };
    const float lfoHz = lfoRateValue->load();
    set (lfoRateReadout,   lfoDivisionCombo.isVisible() ? juce::String ("to tempo")
                                                       : juce::String (lfoHz, lfoHz < 10.0f ? 2 : 1) + " Hz");
    set (lfoPitchReadout,  signedText (lfoPitchValue->load(), " st"));
    set (lfoCutoffReadout, signedText (lfoCutoffValue->load(), " oct"));
    set (lfoAmpReadout,    juce::String (juce::roundToInt (lfoAmpValue->load())) + "%");
    set (bendRangeReadout, juce::String (juce::CharPointer_UTF8 ("\xc2\xb1")) + juce::String (juce::roundToInt (bendRangeValue->load())) + " st");
    set (vibratoReadout,   juce::String (juce::roundToInt (vibratoValue->load())) + " ct");
    const int glideMs = juce::roundToInt (glideValue->load());
    set (glideReadout,     glideMs == 0 ? juce::String ("off") : glideMs < 1000 ? juce::String (glideMs) + " ms"
                                                                                : juce::String ((float) glideMs / 1000.0f, 2) + " s");
}
