// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/FxPage.h"
#include "gui/CrtFrame.h"
#include "gui/NeonStyle.h"

namespace
{
    juce::String percent (float v)   { return juce::String (juce::roundToInt (v)) + "%"; }

    juce::String milliseconds (float ms)
    {
        return ms < 1000.0f ? juce::String (juce::roundToInt (ms)) + " ms" : juce::String (ms / 1000.0f, 2) + " s";
    }

    juce::String hertz (float hz)
    {
        return hz < 1000.0f ? juce::String (juce::roundToInt (hz)) + " Hz" : juce::String (hz / 1000.0f, 1) + " kHz";
    }
}

FxPage::FxPage (NeonSynthProcessor& processor, juce::AudioProcessorValueTreeState& state)
    : synthProcessor (processor), apvts (state)
{
    chorusRateValue   = apvts.getRawParameterValue ("chorusRate");
    chorusDepthValue  = apvts.getRawParameterValue ("chorusDepth");
    chorusMixValue    = apvts.getRawParameterValue ("chorusMix");
    echoSyncValue     = apvts.getRawParameterValue ("echoSync");
    echoDivisionValue = apvts.getRawParameterValue ("echoDivision");
    echoFeedbackValue = apvts.getRawParameterValue ("echoFeedback");
    echoToneValue     = apvts.getRawParameterValue ("echoTone");
    echoPingPongValue = apvts.getRawParameterValue ("echoPingPong");
    echoMixValue      = apvts.getRawParameterValue ("echoMix");

    for (juce::Component* view : { static_cast<juce::Component*> (&chorusView), static_cast<juce::Component*> (&echoView),
                                   static_cast<juce::Component*> (&reverbView) })
        addAndMakeVisible (view);
    chorusView.setComponentID ("chorusView");
    echoView.setComponentID ("echoView");
    reverbView.setComponentID ("reverbView");

    setUpKnob (chorusRateKnob, "chorusRate");
    setUpKnob (chorusDepthKnob, "chorusDepth");
    setUpKnob (chorusMixKnob, "chorusMix");
    setUpKnob (echoTimeKnob, "echoTime");
    setUpKnob (echoFeedbackKnob, "echoFeedback");
    setUpKnob (echoToneKnob, "echoTone");
    setUpKnob (echoMixKnob, "echoMix");
    chorusRateKnob.setTooltip ("CHORUS RATE: how fast the copies' delay swings, 0.05 to 5 Hz. Slow is a gentle shimmer, fast a vibrato");
    chorusDepthKnob.setTooltip ("CHORUS DEPTH: how far the delay swings, up to 5 to 25 ms. More is wider and more detuned; 0 holds it at 15 ms");
    chorusMixKnob.setTooltip ("CHORUS MIX: from the dry sound (0, the chorus is off) to the two copies alone (100%). 40 to 60% is the classic chorus");
    echoTimeKnob.setTooltip ("ECHO TIME: the time between repeats, 1 ms to 2 s (with SYNC off)");
    echoFeedbackKnob.setTooltip ("ECHO FEEDBACK: how much of each repeat comes back, 0 to 95%. More gives more repeats; every setting dies away");
    echoToneKnob.setTooltip ("ECHO TONE: a low-pass in the loop, 500 Hz to 20 kHz. Each repeat passes it once more, so lower is darker, like tape");
    echoMixKnob.setTooltip ("ECHO MIX: how loud the repeats are over the dry sound, which stays as it is. 0 is off");

    // The reverb's knobs: shown and dimmed until v1.15.1, at its planned defaults; they do nothing.
    for (auto [knob, value, hint] : { std::tuple { &reverbSizeKnob, 50.0, "REVERB SIZE (v1.15.1): the room's size and how long it rings" },
                                      std::tuple { &reverbDampingKnob, 40.0, "REVERB DAMPING (v1.15.1): how much sooner the highs die away" },
                                      std::tuple { &reverbMixKnob, 0.0, "REVERB MIX (v1.15.1): how much of the room you hear" } })
    {
        knob->setSliderStyle (juce::Slider::Rotary);
        knob->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        knob->setRange (0.0, 100.0);
        knob->setValue (value, juce::dontSendNotification);
        knob->setColour (juce::Slider::rotarySliderFillColourId,    neon::violet);
        knob->setColour (juce::Slider::rotarySliderOutlineColourId, neon::violet.withAlpha (0.3f));
        knob->setColour (juce::Slider::thumbColourId,               neon::violet);
        knob->setEnabled (false);
        knob->setAlpha (reverbAlpha);
        knob->setTooltip (hint);
        addAndMakeVisible (knob);
    }
    reverbView.setAlpha (reverbAlpha);

    echoDivisionCombo.addItemList (apvts.getParameter ("echoDivision")->getAllValueStrings(), 1);
    echoDivisionCombo.setComponentID ("echoDivision");
    echoDivisionCombo.setTooltip ("ECHO DIVISION: the time between repeats as a note length at the tempo (the DAW's, or the "
                                  "sequencer's TEMPO): from a half note to a sixteenth; \".\" is dotted, \"T\" a triplet");
    echoDivisionCombo.setColour (juce::ComboBox::outlineColourId, neon::violet.withAlpha (0.6f));
    echoDivisionCombo.setColour (juce::ComboBox::textColourId, neon::violet);
    echoDivisionCombo.setColour (juce::ComboBox::arrowColourId, neon::violet);
    addChildComponent (echoDivisionCombo);
    divisionAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, "echoDivision", echoDivisionCombo);

    setUpSwitch (echoSyncButton, "echoSync");
    setUpSwitch (echoPingPongButton, "echoPingPong");
    echoSyncButton.setTooltip ("ECHO SYNC: on, the time is a note length at the tempo (the menu); off, it is TIME in ms");
    echoPingPongButton.setTooltip ("PING-PONG: the repeats take turns left and right; off, each repeat is on both sides");

    for (auto* label : { &chorusRateReadout, &chorusDepthReadout, &chorusMixReadout, &echoTimeReadout, &echoFeedbackReadout,
                         &echoToneReadout, &echoMixReadout, &reverbSizeReadout, &reverbDampingReadout, &reverbMixReadout })
        setUpReadout (*label);
    for (auto* label : { &reverbSizeReadout, &reverbDampingReadout, &reverbMixReadout })
        label->setAlpha (reverbAlpha);
    reverbSizeReadout.setText ("50%", juce::dontSendNotification);
    reverbDampingReadout.setText ("40%", juce::dontSendNotification);
    reverbMixReadout.setText ("0%", juce::dontSendNotification);

    echoHint.setColour (juce::Label::textColourId, neon::violet.withAlpha (0.7f));
    echoHint.setFont (neon::font (12.0f));
    echoHint.setBorderSize ({});
    echoHint.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (echoHint);

    // TIME's knob or the division menu, at once when SYNC changes (a click, the host, a preset).
    syncListener = std::make_unique<juce::ParameterAttachment> (*apvts.getParameter ("echoSync"),
                                                                [this] (float value) { showSync (value >= 0.5f); });
    syncListener->sendInitialUpdate();
    updateReadouts();
}

FxPage::~FxPage() = default;

void FxPage::setUpKnob (juce::Slider& knob, const juce::String& id)
{
    knob.setSliderStyle (juce::Slider::Rotary);
    knob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    knob.setColour (juce::Slider::rotarySliderFillColourId,    neon::violet);
    knob.setColour (juce::Slider::rotarySliderOutlineColourId, neon::violet.withAlpha (0.3f));
    knob.setColour (juce::Slider::thumbColourId,               neon::violet);
    knob.setComponentID (id);   // the tests find every control by its parameter's ID
    addAndMakeVisible (knob);
    sliderAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, id, knob));
}

void FxPage::setUpReadout (juce::Label& label)
{
    label.setColour (juce::Label::textColourId, neon::violet);
    label.setJustificationType (juce::Justification::centred);
    label.setInterceptsMouseClicks (false, false);
    label.setBorderSize ({});
    label.setFont (neon::font (12.0f));   // every readout is 12 px or more at 100%
    addAndMakeVisible (label);
}

void FxPage::setUpSwitch (juce::TextButton& button, const juce::String& id)
{
    // As the header's switches: dim when off, lit and filled when on.
    button.setClickingTogglesState (true);
    button.setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
    button.setColour (juce::TextButton::buttonOnColourId, neon::violet.withAlpha (0.25f));
    button.setColour (juce::TextButton::textColourOffId,  neon::violet.withAlpha (0.55f));
    button.setColour (juce::TextButton::textColourOnId,   neon::violet);
    button.setColour (juce::ComboBox::outlineColourId,    neon::violet.withAlpha (0.6f));
    button.setComponentID (id);
    addAndMakeVisible (button);
    buttonAttachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, id, button));
}

void FxPage::layoutPage()
{
    place (chorusView, { 454, viewTop, 202, viewHeight });
    place (echoView,   { 696, viewTop, 206, viewHeight });
    place (reverbView, { 1034, viewTop, 204, viewHeight });
    place (echoSyncButton,     { 910, 424, 86, 24 });
    place (echoPingPongButton, { 910, 454, 86, 24 });

    const auto row = [this] (std::initializer_list<juce::Slider*> knobs, std::initializer_list<juce::Label*> readouts,
                             const int* xs, int width)
    {
        auto k = knobs.begin();
        auto r = readouts.begin();
        for (size_t i = 0; i < knobs.size(); ++i, ++k, ++r)
        {
            place (**k, { xs[i], knobTop, width, 42 });
            place (**r, { xs[i], knobTop + 56, width, 14 });
        }
    };
    row ({ &chorusRateKnob, &chorusDepthKnob, &chorusMixKnob }, { &chorusRateReadout, &chorusDepthReadout, &chorusMixReadout }, chorusKnobX, 70);
    row ({ &echoTimeKnob, &echoFeedbackKnob, &echoToneKnob, &echoMixKnob },
         { &echoTimeReadout, &echoFeedbackReadout, &echoToneReadout, &echoMixReadout }, echoKnobX, 74);
    row ({ &reverbSizeKnob, &reverbDampingKnob, &reverbMixKnob }, { &reverbSizeReadout, &reverbDampingReadout, &reverbMixReadout }, reverbKnobX, 70);
    place (echoDivisionCombo, { 700, knobTop + 9, 66, 24 });   // in TIME's place while SYNC is on
    place (echoHint, { echoBox.getX() + 10, hintTop, echoBox.getWidth() - 20, 14 });
}

void FxPage::paintPanels (juce::Graphics& g)
{
    neon::crt::frame::drawSection (g, panel.toFloat(), neon::violet, 30.0f);

    for (auto box : { chorusBox, echoBox, reverbBox })
    {
        const float alpha = box == reverbBox ? reverbAlpha : 1.0f;
        const auto r = box.toFloat().reduced (0.5f);
        g.setColour (neon::violet.withAlpha (0.05f * alpha));
        g.fillRect (r.withHeight (23.0f));                             // the header band
        g.setColour (neon::violet.withAlpha (0.35f * alpha));
        g.drawRoundedRectangle (r, 3.0f, 1.0f);
    }

    // The chain: an arrow in each gap, at the boxes' middle.
    for (const int x : { chorusBox.getRight(), echoBox.getRight() })
    {
        const float y = 505.0f, x0 = (float) x + 3.0f, x1 = (float) x + 17.0f;
        juce::Path arrow;
        arrow.startNewSubPath (x0, y);
        arrow.lineTo (x1 - 4.0f, y);
        g.setColour (neon::violet.withAlpha (0.7f));
        g.strokePath (arrow, juce::PathStrokeType (1.5f));
        juce::Path tip;
        tip.addTriangle (x1, y, x1 - 6.0f, y - 4.0f, x1 - 6.0f, y + 4.0f);
        g.fillPath (tip);
    }
}

void FxPage::paintLabels (juce::Graphics& g)
{
    namespace frame = neon::crt::frame;
    frame::drawTitle (g, "FX", juce::Rectangle<int> (panel.getX() + 16, panel.getY() + 10, 300, 18).toFloat(), neon::violet);
    frame::drawHint (g, "on the summed voices, before GAIN",
                     juce::Rectangle<int> (panel.getRight() - 336, panel.getY() + 10, 320, 18).toFloat(), juce::Justification::centredRight);

    const auto dim = neon::violet.withMultipliedAlpha (reverbAlpha);
    const auto name = [&g] (const char* text, juce::Rectangle<int> box, juce::Colour colour)
    {
        frame::drawLabel (g, text, juce::Rectangle<int> (box.getX() + 26, 397, 120, 14).toFloat(), colour);
    };
    name ("CHORUS", chorusBox, neon::violet);
    name ("ECHO", echoBox, neon::violet);
    name ("REVERB", reverbBox, dim);
    frame::drawHint (g, "in v1.15.1", juce::Rectangle<int> (reverbBox.getRight() - 110, 397, 100, 14).toFloat(), juce::Justification::centredRight);

    const auto knobNames = [&g] (std::initializer_list<const char*> names, const int* xs, int width, juce::Colour colour)
    {
        int i = 0;
        for (const auto* text : names)
        {
            frame::drawLabel (g, text, juce::Rectangle<int> (xs[i] - 6, knobTop + 42, width + 12, 14).toFloat(), colour, juce::Justification::centred);
            ++i;
        }
    };
    knobNames ({ "RATE", "DEPTH", "MIX" }, chorusKnobX, 70, neon::violet);
    knobNames ({ "TIME", "FEEDBACK", "TONE", "MIX" }, echoKnobX, 74, neon::violet);
    knobNames ({ "SIZE", "DAMPING", "MIX" }, reverbKnobX, 70, dim);

    frame::drawHint (g, "a short delay, swung by RATE", juce::Rectangle<int> (chorusBox.getX() + 10, hintTop, chorusBox.getWidth() - 20, 14).toFloat());
    frame::drawHint (g, "decay: lows solid, highs dashed", juce::Rectangle<int> (reverbBox.getX() + 10, hintTop, reverbBox.getWidth() - 20, 14).toFloat());
}

void FxPage::paint (juce::Graphics& g)
{
    // The lights: lit while the stage runs (its MIX above 0). The reverb's stays dark until v1.15.1.
    const auto light = [&g, this] (juce::Rectangle<int> box, bool lit)
    {
        const auto c = lightCentre (box) - area.getPosition().toFloat();
        if (lit)
        {
            neon::drawPhosphorDot (g, c, neon::violet, 4.0f);
        }
        else
        {
            g.setColour (neon::violet.withAlpha (box == reverbBox ? 0.25f : 0.4f));
            g.drawEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre (c), 1.0f);
        }
    };
    light (chorusBox, chorusLit);
    light (echoBox, echoLit);
    light (reverbBox, false);
}

void FxPage::showSync (bool sync)
{
    if (std::exchange (syncShown, sync ? 1 : 0) == (sync ? 1 : 0))
        return;
    echoTimeKnob.setVisible (! sync);
    echoDivisionCombo.setVisible (sync);
}

void FxPage::refresh()
{
    const bool chorusOn = chorusMixValue->load() > 0.0f, echoOn = echoMixValue->load() > 0.0f;
    if (chorusOn != chorusLit || echoOn != echoLit)
    {
        chorusLit = chorusOn;
        echoLit = echoOn;
        repaint();
    }
    chorusView.update (chorusRateValue->load(), chorusDepthValue->load() * 0.01f, chorusMixValue->load() * 0.01f);
    echoView.update (synthProcessor.getEchoDelayMs(), echoFeedbackValue->load() * 0.01f, echoToneValue->load(),
                     echoPingPongValue->load() >= 0.5f, echoMixValue->load() * 0.01f);
    updateReadouts();
}

void FxPage::updateReadouts()
{
    const auto set = [] (juce::Label& label, const juce::String& text)
    {
        if (label.getText() != text)
            label.setText (text, juce::dontSendNotification);
    };
    set (chorusRateReadout, juce::String (chorusRateValue->load(), 2) + " Hz");
    set (chorusDepthReadout, percent (chorusDepthValue->load()));
    set (chorusMixReadout, percent (chorusMixValue->load()));
    const float delayMs = synthProcessor.getEchoDelayMs();
    set (echoTimeReadout, milliseconds (delayMs));
    set (echoFeedbackReadout, percent (echoFeedbackValue->load()));
    set (echoToneReadout, hertz (echoToneValue->load()));
    set (echoMixReadout, percent (echoMixValue->load()));

    const bool sync = echoSyncValue->load() >= 0.5f, pingPong = echoPingPongValue->load() >= 0.5f;
    const auto when = sync ? apvts.getParameter ("echoDivision")->getCurrentValueAsText() + " (" + milliseconds (delayMs) + ")"
                           : milliseconds (delayMs);
    set (echoHint, "repeats every " + when + (pingPong ? ", L and R in turn" : ", on both sides"));
}
