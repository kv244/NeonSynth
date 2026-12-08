// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/FeedbackPage.h"
#include "gui/CrtFrame.h"
#include "gui/NeonStyle.h"
#include "dsp/Modulation.h"   // the LFO's and the wheel's positions (NeonSynthProcessor::getModulation)

namespace
{
    constexpr float unusedAlpha = 0.45f;   // as the editor dims a control that does nothing at the moment

    // The sources -> PITCH and -> FOLD act on (as FM and Fold): Oscillator (0) and Random (3).
    bool usesPitchAndFold (int source) noexcept   { return source == 0 || source == 3; }

    const char* const pitchHint =
        "-> PITCH: the voice's filtered output swings the oscillator's phase (self-FM, through the same input as "
        "INDEX). A little adds edge and growl; more turns the tone rough and unstable. Positive and negative "
        "amounts sound different. 0 is off";
    const char* const foldHint =
        "-> FOLD: the filtered output pushes the fold's DRIVE up on one half of each wave and down on the other, "
        "so the fold changes cycle by cycle (a growl); negative amounts swap the halves. Needs FOLD above 0 to be heard. 0 is off";
    const char* const unusableHint =
        " Acts on the Oscillator and Random sources only (it works on their wave); Sample and Granular ignore it";
}

double FeedbackPage::TuneKnob::snapValue (double attemptedValue, DragMode)
{
    if (juce::ModifierKeys::currentModifiers.isShiftDown())
        return attemptedValue;                                   // Shift: any ratio
    if (attemptedValue < 0.375)
        return 0.25;                                             // the knob's bottom: a quarter of the period
    return juce::jlimit (0.5, 4.0, std::round (attemptedValue * 2.0) / 2.0);   // 0.5, 1, 1.5 ... 4
}

void FeedbackPage::TuneKnob::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    if (e.mods.isShiftDown())
    {
        juce::Slider::mouseWheelMove (e, wheel);
        return;
    }
    auto bigger = wheel;
    bigger.deltaX *= 4.0f;
    bigger.deltaY *= 4.0f;
    juce::Slider::mouseWheelMove (e, bigger);
}

FeedbackPage::FeedbackPage (NeonSynthProcessor& processor, juce::AudioProcessorValueTreeState& state)
    : synthProcessor (processor), apvts (state)
{
    pitchValue  = apvts.getRawParameterValue ("fbPitch");
    foldValue   = apvts.getRawParameterValue ("fbFold");
    delayValue  = apvts.getRawParameterValue ("fbDelay");
    tuneValue   = apvts.getRawParameterValue ("fbTune");
    velValue    = apvts.getRawParameterValue ("feedbackVel");
    lfoValue    = apvts.getRawParameterValue ("lfoFeedback");
    sourceValue = apvts.getRawParameterValue ("source");

    addAndMakeVisible (loopView);
    loopView.setComponentID ("loopView");

    const std::pair<juce::Slider*, const char*> knobs[] = {
        { &pitchKnob, "fbPitch" }, { &foldKnob, "fbFold" }, { &delayKnob, "fbDelay" }, { &tuneKnob, "fbTune" },
        { &velKnob, "feedbackVel" }, { &lfoKnob, "lfoFeedback" } };
    for (size_t i = 0; i < std::size (knobs); ++i)
    {
        setUpKnob (*knobs[i].first, knobs[i].second);
        attachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, knobs[i].second, *knobs[i].first);
    }
    delayKnob.setTooltip ("-> DELAY: the filtered output goes round a short delay, tuned to the note by TUNE, back into "
                          "the filter: a comb that rings like a plucked string. Positive amounts ring on every harmonic, "
                          "negative ones an octave lower on the odd harmonics, hollow like a clarinet. CUTOFF damps the "
                          "ringing. Works on every source. 0 is off");
    tuneKnob.setTooltip ("TUNE: the delay's length as a multiple of the note's period (1 = the note itself, 2 = an octave "
                         "below, 0.5 = an octave above). Snaps to whole and half ratios; hold Shift for any value, double-click for 1");
    tuneKnob.setDoubleClickReturnValue (true, 1.0);
    velKnob.setDoubleClickReturnValue (true, 0.0);
    velKnob.setTooltip ("VEL: how far a note's velocity scales the three routes, from -100% (harder notes turn them off) to "
                        "+100% (harder notes double them). A route at 0 stays off. Each route still comes to its full amount at most");
    lfoKnob.setDoubleClickReturnValue (true, 0.0);
    lfoKnob.setTooltip ("LFO: how far the LFO swells and thins the three routes: each is scaled by 1 + LFO x this, from -100% "
                        "(the LFO at its peak turns them off) to +100% (doubles them). Uses the MODULATION LFO's shape and rate. "
                        "A route at 0 stays off");

    for (auto* label : { &pitchReadout, &foldReadout, &delayReadout, &tuneReadout, &velReadout, &lfoReadout })
    {
        label->setColour (juce::Label::textColourId, neon::hot);
        label->setJustificationType (juce::Justification::centred);
        label->setInterceptsMouseClicks (false, false);
        label->setBorderSize ({});
        label->setFont (neon::font (12.0f));   // every readout is 12 px or more at 100%
        addAndMakeVisible (label);
    }

    pitchAndFoldUsable = ! usesPitchAndFold (juce::roundToInt (sourceValue->load()));   // forces the first update
    updateUsability (usesPitchAndFold (juce::roundToInt (sourceValue->load())));
    updateReadouts();
}

FeedbackPage::~FeedbackPage() = default;

void FeedbackPage::setUpKnob (juce::Slider& knob, const char* parameterId)
{
    knob.setSliderStyle (juce::Slider::Rotary);
    knob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    knob.setColour (juce::Slider::rotarySliderFillColourId,    neon::hot);
    knob.setColour (juce::Slider::rotarySliderOutlineColourId, neon::hot.withAlpha (0.3f));
    knob.setColour (juce::Slider::thumbColourId,               neon::hot);
    knob.setComponentID (parameterId);   // the tests find every control by its parameter's ID
    addAndMakeVisible (knob);
}

void FeedbackPage::layoutPage()
{
    place (loopView, loopArea);
    juce::Slider* knobs[] = { &pitchKnob, &foldKnob, &delayKnob, &tuneKnob, &velKnob, &lfoKnob };
    juce::Label* readouts[] = { &pitchReadout, &foldReadout, &delayReadout, &tuneReadout, &velReadout, &lfoReadout };
    for (int i = 0; i < numKnobs; ++i)
    {
        const int x = knobColumns[i % 2], y = knobRows[i / 2];
        place (*knobs[i], { x, y, 70, 42 });
        place (*readouts[i], { x, y + 56, 70, 14 });
    }
}

void FeedbackPage::paintPanels (juce::Graphics& g)
{
    neon::crt::frame::drawSection (g, panel.toFloat(), neon::hot, 30.0f);

    // The dotted line between the picture and the knobs.
    g.setColour (neon::hot.withAlpha (0.3f));
    for (int y = panel.getY() + 40; y < panel.getBottom() - 12; y += 5)
        g.fillRect ((float) dividerX, (float) y, 1.0f, 2.0f);
}

void FeedbackPage::paintLabels (juce::Graphics& g)
{
    namespace frame = neon::crt::frame;
    frame::drawTitle (g, "FEEDBACK", juce::Rectangle<int> (panel.getX() + 16, panel.getY() + 10, 300, 18).toFloat(), neon::hot);
    frame::drawHint (g, "the voice feeds its own filtered output back",
                     juce::Rectangle<int> (panel.getRight() - 336, panel.getY() + 10, 320, 18).toFloat(), juce::Justification::centredRight);

    const auto arrow = juce::String (juce::CharPointer_UTF8 ("\xe2\x86\x92 "));   // "->" as an arrow
    const juce::String names[] = { arrow + "PITCH", arrow + "FOLD", arrow + "DELAY", "TUNE", "VEL", "LFO" };
    for (int i = 0; i < numKnobs; ++i)
    {
        const bool dimmed = i < 2 && ! pitchAndFoldUsable;
        frame::drawLabel (g, names[i], juce::Rectangle<int> (knobColumns[i % 2] - 10, knobRows[i / 2] + 42, 90, 14).toFloat(),
                          dimmed ? neon::hot.withMultipliedAlpha (unusedAlpha) : neon::hot, juce::Justification::centred);
    }
    frame::drawHint (g, "PITCH and FOLD work on Oscillator and Random; DELAY on every source.",
                     juce::Rectangle<int> (loopArea.getX(), panel.getBottom() - 22, 520, 14).toFloat());
}

void FeedbackPage::refresh()
{
    updateUsability (usesPitchAndFold (juce::roundToInt (sourceValue->load())));
    updateReadouts();
    loopView.update (pitchValue->load() / 100.0f, foldValue->load() / 100.0f, delayValue->load() / 100.0f,
                     tuneValue->load(), pitchAndFoldUsable);

    // The LFO FEEDBACK tag follows the LFO while it shows; at 0% it is hidden and nothing repaints.
    const auto& modulation = synthProcessor.getModulation();
    const int amount = juce::roundToInt (lfoValue->load());
    const FeedbackLfoTag::State now { amount, amount != 0 ? modulation.getLfoPhase() : 0.0f,
                                      amount != 0 ? modulation.getLfoValue() : 0.0f };
    if (now != lfoTag)
    {
        lfoTag = now;
        repaint (FeedbackLfoTag::bounds() - area.getPosition());
    }
}

void FeedbackPage::paintOverChildren (juce::Graphics& g)
{
    FeedbackLfoTag::paint (g, -area.getPosition(), lfoTag);
}

void FeedbackPage::updateUsability (bool usable)
{
    if (usable == pitchAndFoldUsable)
        return;
    pitchAndFoldUsable = usable;
    const float alpha = usable ? 1.0f : unusedAlpha;
    for (juce::Component* c : { static_cast<juce::Component*> (&pitchKnob), static_cast<juce::Component*> (&pitchReadout),
                                static_cast<juce::Component*> (&foldKnob), static_cast<juce::Component*> (&foldReadout) })
        c->setAlpha (alpha);
    pitchKnob.setTooltip (juce::String (pitchHint) + (usable ? "" : "." + juce::String (unusableHint)));
    foldKnob.setTooltip (juce::String (foldHint) + (usable ? "" : "." + juce::String (unusableHint)));
    backdropChanged ({ knobColumns[0] - 10, knobRows[0] + 42, 240, 14 });   // the dimmed names
}

void FeedbackPage::updateReadouts()
{
    // Rounded first, so a hair either side of 0 reads "0%", not "-0%".
    const auto percent = [] (float v)
    {
        const int p = juce::roundToInt (v);
        return (p > 0 ? "+" : "") + juce::String (p) + "%";
    };
    pitchReadout.setText (percent (pitchValue->load()), juce::dontSendNotification);
    foldReadout.setText (percent (foldValue->load()), juce::dontSendNotification);
    delayReadout.setText (percent (delayValue->load()), juce::dontSendNotification);
    tuneReadout.setText (juce::String (tuneValue->load(), 2) + juce::String (juce::CharPointer_UTF8 (" \xc3\x97")), juce::dontSendNotification);
    velReadout.setText (percent (velValue->load()), juce::dontSendNotification);
    lfoReadout.setText (percent (lfoValue->load()), juce::dontSendNotification);
}
