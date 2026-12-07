// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

// The MODULATION panel's TOUCH tab (v1.16.2): see TouchControls.h and layout-spec.md, section 1.

#include "gui/TouchControls.h"
#include "gui/CrtFrame.h"

//==============================================================================
AtView::AtView()
{
    setTooltip ("The key pressure (aftertouch) over the last two seconds, now at the dot");
}

void AtView::push (float pressure)
{
    pressure = juce::jlimit (0.0f, 1.0f, pressure);
    newest = (newest + 1) % historyLength;
    history[(size_t) newest] = pressure;

    // An idle keyboard sends no pressure: once the trace has run flat there is nothing to redraw.
    const bool nowFlat = std::all_of (history.begin(), history.end(), [] (float v) { return v == 0.0f; });
    if (! (nowFlat && flat) && isVisible())
        repaint();
    flat = nowFlat;
}

void AtView::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    neon::drawPanel (g, bounds, neon::green);
    const auto plot = bounds.reduced (6.0f, 8.0f);

    const auto xFor = [&plot] (int age) { return plot.getRight() - plot.getWidth() * (float) age / (float) (historyLength - 1); };
    const auto yFor = [&plot] (float v) { return plot.getBottom() - plot.getHeight() * v; };

    juce::Path trace;
    for (int age = historyLength - 1; age >= 0; --age)
    {
        const float v = history[(size_t) ((newest - age + historyLength) % historyLength)];
        if (age == historyLength - 1)
            trace.startNewSubPath (xFor (age), yFor (v));
        else
            trace.lineTo (xFor (age), yFor (v));
    }
    neon::strokeGlow (g, trace, neon::green, 1.3f);
    neon::drawPhosphorDot (g, { xFor (0), yFor (history[(size_t) newest]) }, neon::green, 4.5f);
}

//==============================================================================
TouchControls::TouchControls (juce::Component& parent, juce::AudioProcessorValueTreeState& apvts)
{
    cutoffValue  = apvts.getRawParameterValue ("atCutoff");
    ampValue     = apvts.getRawParameterValue ("atAmp");
    vibratoValue = apvts.getRawParameterValue ("atVibrato");

    // LFO / TOUCH: radio tabs, coloured as the envelope's AMP / FILTER / PITCH tabs are.
    for (auto* button : { &lfoTab, &touchTab })
    {
        button->setClickingTogglesState (true);
        button->setRadioGroupId (3);
        button->setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
        button->setColour (juce::TextButton::buttonOnColourId, neon::green.withAlpha (0.25f));
        button->setColour (juce::TextButton::textColourOffId,  neon::green.withAlpha (0.55f));
        button->setColour (juce::TextButton::textColourOnId,   neon::green);
        button->setColour (juce::ComboBox::outlineColourId,    neon::green.withAlpha (0.5f));
        parent.addAndMakeVisible (button);
    }
    lfoTab.setConnectedEdges (juce::Button::ConnectedOnRight);
    touchTab.setConnectedEdges (juce::Button::ConnectedOnLeft);
    lfoTab.setTooltip ("Show the LFO: its shape, rate and how far it moves pitch, cutoff and level");
    touchTab.setTooltip ("Show aftertouch: how pressing a held key harder moves the cutoff, the level and the vibrato");
    lfoTab.onClick   = [this] { if (lfoTab.getToggleState()   && onTabChosen != nullptr) onTabChosen (0); };
    touchTab.onClick = [this] { if (touchTab.getToggleState() && onTabChosen != nullptr) onTabChosen (1); };

    pressureBar.setTooltip ("Where the key pressure (aftertouch) is now, from any MIDI keyboard that sends it");

    const std::pair<juce::Slider*, const char*> knobs[] = { { &cutoffKnob, "atCutoff" }, { &ampKnob, "atAmp" }, { &vibratoKnob, "atVibrato" } };
    for (size_t i = 0; i < std::size (knobs); ++i)
    {
        auto& knob = *knobs[i].first;
        // As PlayPage::setUpKnob (knob, neon::green): the panel's other knobs.
        knob.setSliderStyle (juce::Slider::Rotary);
        knob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        knob.setColour (juce::Slider::rotarySliderFillColourId,    neon::green);
        knob.setColour (juce::Slider::rotarySliderOutlineColourId, neon::green.withAlpha (0.3f));
        knob.setColour (juce::Slider::thumbColourId,               neon::green);
        attachments[i] = std::make_unique<SliderAttachment> (apvts, knobs[i].second, knob);
        knob.setDoubleClickReturnValue (true, 0.0);   // every route's "off"
        knob.setComponentID (knobs[i].second);
    }
    cutoffKnob.setTooltip (juce::CharPointer_UTF8 ("AT \xe2\x86\x92 CUTOFF: how far full pressure moves the cutoff, in octaves up (+) or down (-)"));
    ampKnob.setTooltip (juce::CharPointer_UTF8 ("AT \xe2\x86\x92 AMP: how much of a note's level waits for pressure. At 100% a note starts "
                                                "silent and swells to its full level as you press; it never goes above it"));
    // The engine's AT vibrato rides the mod wheel's vibrato (Modulation::vibratoRateHz), not the LFO.
    vibratoKnob.setTooltip (juce::CharPointer_UTF8 ("AT \xe2\x86\x92 VIBRATO: how much vibrato full pressure adds, in cents, "
                                                    "at the mod wheel vibrato's rate"));

    pressureReadout.setJustificationType (juce::Justification::centredRight);
    for (auto* label : { &pressureReadout, &cutoffReadout, &ampReadout, &vibratoReadout })
    {
        label->setColour (juce::Label::textColourId, neon::green);
        if (label != &pressureReadout)
            label->setJustificationType (juce::Justification::centred);
        label->setInterceptsMouseClicks (false, false);
        label->setBorderSize ({});
        label->setFont (neon::font (12.0f));   // every readout is 12 px or more at 100%
    }

    pressureBar.setComponentID ("pressureBar");
    atView.setComponentID ("atView");
    lfoTab.setComponentID (lfoTabId);
    touchTab.setComponentID (touchTabId);

    for (juce::Component* c : { static_cast<juce::Component*> (&pressureBar), static_cast<juce::Component*> (&pressureReadout),
                                static_cast<juce::Component*> (&atView), static_cast<juce::Component*> (&cutoffKnob),
                                static_cast<juce::Component*> (&ampKnob), static_cast<juce::Component*> (&vibratoKnob),
                                static_cast<juce::Component*> (&cutoffReadout), static_cast<juce::Component*> (&ampReadout),
                                static_cast<juce::Component*> (&vibratoReadout) })
        parent.addChildComponent (c);   // shown by showTab (1)
    refresh (0.0f);
}

TouchControls::~TouchControls() = default;

void TouchControls::showTab (int tab)
{
    tabShown = tab;
    const bool touch = tab == 1;
    lfoTab.setToggleState (! touch, juce::dontSendNotification);
    touchTab.setToggleState (touch, juce::dontSendNotification);
    for (juce::Component* c : { static_cast<juce::Component*> (&pressureBar), static_cast<juce::Component*> (&pressureReadout),
                                static_cast<juce::Component*> (&atView), static_cast<juce::Component*> (&cutoffKnob),
                                static_cast<juce::Component*> (&ampKnob), static_cast<juce::Component*> (&vibratoKnob),
                                static_cast<juce::Component*> (&cutoffReadout), static_cast<juce::Component*> (&ampReadout),
                                static_cast<juce::Component*> (&vibratoReadout) })
        c->setVisible (touch);
}

void TouchControls::layout (juce::Point<int> pageOrigin)
{
    // Design-grid rectangles (layout-spec.md), moved into the page's own coordinates.
    const auto place = [pageOrigin] (juce::Component& c, juce::Rectangle<int> r) { c.setBounds (r - pageOrigin); };
    place (lfoTab, { 1148, 367, 44, 22 });   // in the title row, 7 below the panel's top as the envelope's tabs
    place (touchTab, { 1192, 367, 56, 22 });
    place (pressureBar, { 1022, 432, 150, 10 });   // the RATE row
    place (pressureReadout, { 1176, 429, 72, 16 });
    place (atView, { 980, 460, 84, 70 });          // the LFO picture's place
    juce::Slider* knobs[] = { &cutoffKnob, &ampKnob, &vibratoKnob };
    juce::Label*  reads[] = { &cutoffReadout, &ampReadout, &vibratoReadout };
    for (int i = 0; i < 3; ++i)
    {
        place (*knobs[i], { 1068 + 60 * i, 460, 60, 42 });   // the LFO depth knobs' places
        place (*reads[i], { 1068 + 60 * i, 516, 60, 14 });
    }
}

void TouchControls::paintLabels (juce::Graphics& g, int panelTop) const
{
    if (tabShown != 1)
        return;
    namespace frame = neon::crt::frame;
    const int m = panelTop;
    frame::drawHint (g, "aftertouch: press a held key harder", juce::Rectangle<int> (980, m + 36, 268, 24).toFloat());
    frame::drawLabel (g, "PRES", juce::Rectangle<int> (980, m + 69, 40, 16).toFloat(), neon::green);
    const char* names[] = { "CUTOFF", "AMP", "VIBRATO" };
    for (int i = 0; i < 3; ++i)
        frame::drawLabel (g, names[i], juce::Rectangle<int> (1068 + 60 * i, m + 142, 60, 14).toFloat(), neon::green,
                          juce::Justification::centred);
}

void TouchControls::refresh (float pressure)
{
    pressureBar.update (pressure);
    atView.push (pressure);

    const auto set = [] (juce::Label& label, const juce::String& text) { label.setText (text, juce::dontSendNotification); };
    set (pressureReadout, juce::String (juce::roundToInt (pressure * 100.0f)) + "%");
    // Rounded first, so a hair either side of 0 reads "0.00 oct", as LFO CUTOFF's readout does.
    const float octaves = (float) juce::roundToInt (cutoffValue->load() * 100.0f) / 100.0f;
    set (cutoffReadout, (octaves > 0.0f ? "+" : "") + juce::String (octaves, 2) + " oct");
    set (ampReadout, juce::String (juce::roundToInt (ampValue->load())) + "%");
    set (vibratoReadout, juce::String (juce::roundToInt (vibratoValue->load())) + " ct");
}
