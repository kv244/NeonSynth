// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/GrainPage.h"
#include "gui/CrtFrame.h"
#include "gui/NeonStyle.h"
#include "dsp/GrainMovement.h"

namespace
{
    constexpr float unusedAlpha = 0.45f;   // as FeedbackPage dims what the source ignores
    constexpr int granularSource = (int) NeonSynthVoice::Source::granular;

    const char* const sizeSpreadHint = "SIZE SPREAD: how far each grain's length may differ from SIZE, up to this share, "
                                       "longer or shorter. 0 = every grain the same";
    const char* const panSpreadHint  = "PAN SPREAD: each grain lands at its own place left or right of the voice's position. "
                                       "0 = all in the voice's place; 100% = anywhere";
    const char* const freezeHint     = "FREEZE: holds the cloud where it is. POS still moves it; letting go resumes SCAN from there";
    const char* const scanSyncHint   = "SCAN SYNC: SCAN picks a note length (a whole bar ... 1/16T) as the time to cross the whole "
                                       "sample, to the tempo; its sign is the direction";
    const char* const unusableHint   = ". Acts on the Granular source";

    const juce::String plusMinus = juce::String (juce::CharPointer_UTF8 ("\xc2\xb1"));
}

juce::String GrainPage::scanText (float scan, bool sync)
{
    if (scan == 0.0f)
        return "frozen";
    if (! sync)
        return (scan > 0.0f ? "+" : "") + juce::String (scan, 2) + "x";
    const juce::String division = GrainMovement::divisionName (GrainMovement::syncDivision (scan));
    return scan > 0.0f ? division + " >" : "< " + division;
}

GrainPage::GrainPage (NeonSynthProcessor& processor, juce::AudioProcessorValueTreeState& state)
    : synthProcessor (processor), apvts (state), grainView (processor, state)
{
    sizeSpreadValue = apvts.getRawParameterValue ("grSizeSpread");
    panSpreadValue  = apvts.getRawParameterValue ("grPanSpread");
    freezeValue     = apvts.getRawParameterValue ("grFreeze");
    scanSyncValue   = apvts.getRawParameterValue ("grScanSync");
    sourceValue     = apvts.getRawParameterValue ("source");
    posValue        = apvts.getRawParameterValue ("grPos");
    scanValue       = apvts.getRawParameterValue ("grScan");
    sizeValue       = apvts.getRawParameterValue ("grSize");
    sprayValue      = apvts.getRawParameterValue ("grSpray");
    widthValue      = apvts.getRawParameterValue ("width");
    snapshot.grains.reserve ((size_t) NeonSynthProcessor::numVoices * NeonSynthVoice::Telemetry::maxShownGrains);

    grainView.setComponentID ("grainView");
    grainField.setComponentID ("grainField");
    addAndMakeVisible (grainView);
    addAndMakeVisible (grainField);

    setUpKnob (sizeSpreadKnob, "grSizeSpread");
    setUpKnob (panSpreadKnob, "grPanSpread");
    knobAttachments[0] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "grSizeSpread", sizeSpreadKnob);
    knobAttachments[1] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "grPanSpread", panSpreadKnob);
    setUpSwitch (freezeButton, "grFreeze");
    setUpSwitch (scanSyncButton, "grScanSync");
    switchAttachments[0] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "grFreeze", freezeButton);
    switchAttachments[1] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, "grScanSync", scanSyncButton);

    for (auto* label : { &sizeSpreadReadout, &panSpreadReadout, &headReadout })
    {
        label->setColour (juce::Label::textColourId, neon::magenta);
        label->setJustificationType (juce::Justification::centred);
        label->setInterceptsMouseClicks (false, false);
        label->setBorderSize ({});
        label->setFont (neon::font (12.0f));   // every readout is 12 px or more at 100%
        addAndMakeVisible (label);
    }
    headReadout.setJustificationType (juce::Justification::centredRight);

    usable = juce::roundToInt (sourceValue->load()) != granularSource;   // forces the first update
    updateUsability (! usable);
    gather();
    updateReadouts();
}

GrainPage::~GrainPage() = default;

void GrainPage::setUpKnob (juce::Slider& knob, const char* parameterId)
{
    knob.setSliderStyle (juce::Slider::Rotary);
    knob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    knob.setColour (juce::Slider::rotarySliderFillColourId,    neon::magenta);
    knob.setColour (juce::Slider::rotarySliderOutlineColourId, neon::magenta.withAlpha (0.3f));
    knob.setColour (juce::Slider::thumbColourId,               neon::magenta);
    knob.setDoubleClickReturnValue (true, 0.0);
    knob.setComponentID (parameterId);   // the tests find every control by its parameter's ID
    addAndMakeVisible (knob);
}

void GrainPage::setUpSwitch (juce::TextButton& button, const char* parameterId)
{
    // As the header's switches: dim when off, lit and filled when on.
    button.setClickingTogglesState (true);
    button.setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
    button.setColour (juce::TextButton::buttonOnColourId, neon::magenta.withAlpha (0.28f));
    button.setColour (juce::TextButton::textColourOffId,  neon::magenta.withAlpha (0.55f));
    button.setColour (juce::TextButton::textColourOnId,   neon::crt::frame::lit (neon::magenta));
    button.setColour (juce::ComboBox::outlineColourId,    neon::magenta.withAlpha (0.6f));
    button.setComponentID (parameterId);
    addAndMakeVisible (button);
}

void GrainPage::layoutPage()
{
    place (grainView, viewArea);
    place (grainField, fieldArea);
    place (sizeSpreadKnob, { knobX[0], knobY, 70, 42 });
    place (panSpreadKnob,  { knobX[1], knobY, 70, 42 });
    place (sizeSpreadReadout, { knobX[0], knobY + 56, 70, 14 });
    place (panSpreadReadout,  { knobX[1], knobY + 56, 70, 14 });
    place (freezeButton, freezeArea);
    place (scanSyncButton, scanSyncArea);
    place (headReadout, headArea);
}

void GrainPage::paintPanels (juce::Graphics& g)
{
    neon::crt::frame::drawSection (g, panel.toFloat(), neon::magenta, 30.0f);

    // The dotted line between the views and the controls.
    g.setColour (neon::magenta.withAlpha (0.3f));
    for (int y = 396; y < 618; y += 5)
        g.fillRect ((float) dividerX, (float) y, 1.0f, 2.0f);
}

void GrainPage::paintLabels (juce::Graphics& g)
{
    namespace frame = neon::crt::frame;
    frame::drawTitle (g, "GRAIN", juce::Rectangle<int> (panel.getX() + 16, panel.getY() + 10, 300, 22).toFloat(), neon::magenta);
    frame::drawHint (g, "a cloud of short grains read from the sample",
                     juce::Rectangle<int> (panel.getRight() - 336, panel.getY() + 10, 320, 18).toFloat(), juce::Justification::centredRight);
    frame::drawHint (g, "a dot is a grain, ^ the voice's own pan. Spreads at 0: the cloud as before.",
                     juce::Rectangle<int> (viewArea.getX(), 604, viewArea.getWidth(), 14).toFloat());

    const auto hue = usable ? neon::magenta : neon::magenta.withMultipliedAlpha (unusedAlpha);
    frame::drawLabel (g, "SIZE SPREAD", juce::Rectangle<int> (knobX[0] - 10, knobY + 42, 90, 14).toFloat(), hue, juce::Justification::centred);
    frame::drawLabel (g, "PAN SPREAD",  juce::Rectangle<int> (knobX[1] - 10, knobY + 42, 90, 14).toFloat(), hue, juce::Justification::centred);

    const char* const hints[] = { "FREEZE holds the head;", "POS still moves it.", "SYNC: SCAN is the time to", "cross, > or <, on the beat." };
    const int hintY[] = { 512, 526, 546, 560 };
    for (int i = 0; i < 4; ++i)
        frame::drawHint (g, usable ? hints[i] : (i == 0 ? "Acts on the Granular source." : ""), juce::Rectangle<int> (1060, hintY[i], 190, 14).toFloat());
    frame::drawLabel (g, "HEAD", juce::Rectangle<int> (1060, headArea.getY(), 40, 14).toFloat(), hue);
}

void GrainPage::refresh()
{
    updateUsability (juce::roundToInt (sourceValue->load()) == granularSource);
    gather();
    grainView.refresh (snapshot);
    grainField.refresh (snapshot);
    updateReadouts();
}

void GrainPage::gather()
{
    auto& s = snapshot;
    s.position   = posValue->load();
    s.spray      = sprayValue->load();
    s.sizeMs     = sizeValue->load();
    s.sizeSpread = sizeSpreadValue->load() * 0.01f;
    s.panSpread  = panSpreadValue->load() * 0.01f;
    s.scan       = scanValue->load();
    s.freeze     = freezeValue->load() > 0.5f;
    s.scanSync   = scanSyncValue->load() > 0.5f;
    s.granular   = juce::roundToInt (sourceValue->load()) == granularSource;
    s.sampleSeconds = synthProcessor.withCurrentSample ([] (const SampleData* sample)
                                                        { return sample != nullptr ? (float) sample->getLengthSeconds() : 0.0f; });

    // The voices' clouds (lock-free, relaxed: fields may be from neighbouring blocks, fine for display).
    s.headLive = false;
    s.head = s.position;
    s.voicePan = 0.0f;
    s.grains.clear();
    for (const auto& v : synthProcessor.getVoiceViews())
    {
        const float head = v.grainHead.load (std::memory_order_relaxed);
        if (head < 0.0f)
            continue;
        if (! s.headLive)
        {
            s.headLive = true;
            s.head = head;
            const int note = v.note.load (std::memory_order_relaxed);
            const float notePan = juce::jlimit (-1.0f, 1.0f, (float) (note - NeonSynthVoice::panCentreNote) / NeonSynthVoice::panSpreadSemitones);
            s.voicePan = note >= 0 ? notePan * widthValue->load() : 0.0f;
        }
        for (size_t g = 0; g < v.grainPositions.size(); ++g)
            if (const float position = v.grainPositions[g].load (std::memory_order_relaxed); position >= 0.0f)
                s.grains.push_back ({ position, v.grainPans[g].load (std::memory_order_relaxed), v.grainSizes[g].load (std::memory_order_relaxed) });
    }
}

void GrainPage::updateUsability (bool nowUsable)
{
    if (nowUsable == usable)
        return;
    usable = nowUsable;
    const float alpha = usable ? 1.0f : unusedAlpha;
    for (juce::Component* c : { static_cast<juce::Component*> (&sizeSpreadKnob), static_cast<juce::Component*> (&panSpreadKnob),
                                static_cast<juce::Component*> (&freezeButton), static_cast<juce::Component*> (&scanSyncButton),
                                static_cast<juce::Component*> (&sizeSpreadReadout), static_cast<juce::Component*> (&panSpreadReadout),
                                static_cast<juce::Component*> (&headReadout) })
        c->setAlpha (alpha);
    const juce::String suffix = usable ? "" : unusableHint;
    sizeSpreadKnob.setTooltip (sizeSpreadHint + suffix);
    panSpreadKnob.setTooltip (panSpreadHint + suffix);
    freezeButton.setTooltip (freezeHint + suffix);
    scanSyncButton.setTooltip (scanSyncHint + suffix);
    backdropChanged ({ knobX[0] - 10, knobY + 42, 190, 14 });   // the dimmed names
    backdropChanged ({ 1060, 512, 190, 88 });                   // the hints and HEAD
}

void GrainPage::updateReadouts()
{
    const int size = juce::roundToInt (sizeSpreadValue->load());
    sizeSpreadReadout.setText (size == 0 ? juce::String ("0%") : plusMinus + juce::String (size) + "%", juce::dontSendNotification);
    panSpreadReadout.setText (juce::String (juce::roundToInt (panSpreadValue->load())) + "%", juce::dontSendNotification);

    const auto headPercent = juce::String (juce::roundToInt (snapshot.head * 100.0f)) + "%";
    juce::String head = headPercent;
    if (snapshot.freeze)
        head = headPercent + " held";
    else if (snapshot.scanSync && snapshot.scan != 0.0f)
        head = headPercent + "  " + scanText (snapshot.scan, true);
    headReadout.setText (head, juce::dontSendNotification);
}
