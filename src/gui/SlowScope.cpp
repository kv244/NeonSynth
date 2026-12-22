// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/SlowScope.h"
#include "gui/NeonStyle.h"

namespace
{
    constexpr float dimmedControls = 0.28f;   // no note, or no single cycle: the bar dims (still clickable)
    constexpr int chopSteps = 16;             // CHOP's steps: 15 ticks along the bottom of the wave area

    void styleButton (juce::TextButton& button, juce::Colour hue)
    {
        button.setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
        button.setColour (juce::TextButton::buttonOnColourId, hue.withAlpha (0.16f));
        button.setColour (juce::TextButton::textColourOffId,  hue);
        button.setColour (juce::TextButton::textColourOnId,   hue);
        button.setColour (juce::ComboBox::outlineColourId,    hue.withAlpha (0.70f));
        button.setWantsKeyboardFocus (false);              // the computer keys play notes
        button.setMouseClickGrabsKeyboardFocus (false);
    }

    juce::Rectangle<float> localF (juce::Rectangle<int> designRect)
    {
        return SlowScope::Design::local (designRect).toFloat();
    }
}

SlowScope::SlowScope()
{
    styleButton (slowButton, neon::cyan);
    styleButton (pauseButton, neon::cyan);
    styleButton (stepButton, neon::cyan);
    styleButton (pinButton, neon::amber);   // the reference's colour

    slowButton.setTitle ("Slow motion");
    pauseButton.setTitle ("Pause slow motion");
    stepButton.setTitle ("Step one cycle");
    pinButton.setTitle ("Pin reference cycle");
    rateSlider.setTitle ("Slow motion rate");
    setTooltip ("Slow motion: one cycle of the lowest voice, after the filter, drawn slowly enough to follow. "
                "PAUSE holds it, STEP takes the next cycle, PIN keeps one to compare with");
    slowButton.setTooltip ("SLOW: one cycle at a pace you can watch");
    pauseButton.setTooltip ("Hold the cycle still; STEP then takes the next one");
    stepButton.setTooltip ("STEP: take the next cycle the voice plays (keeps this one as 'before')");
    pinButton.setTooltip ("Keep this cycle as an amber reference while you change the sound");

    for (auto* toggle : { &slowButton, &pauseButton, &pinButton })
        toggle->setClickingTogglesState (true);

    slowButton.onClick = [this]
    {
        setSlow (slowButton.getToggleState(), juce::sendNotification);
    };
    pauseButton.onClick = [this]
    {
        model.setPaused (pauseButton.getToggleState(), juce::Time::getMillisecondCounterHiRes());
        refreshControls();
        repaint();
    };
    stepButton.onClick = [this] { model.step(); };
    pinButton.onClick = [this]
    {
        model.setPinned (pinButton.getToggleState());
        rebuildPaths();
        repaint();
    };

    rateSlider.setSliderStyle (juce::Slider::LinearHorizontal);   // the house bar, as WIDTH and MIX
    rateSlider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    rateSlider.setColour (juce::Slider::thumbColourId,      neon::cyan);
    rateSlider.setColour (juce::Slider::trackColourId,      neon::cyan.withAlpha (0.3f));
    rateSlider.setColour (juce::Slider::backgroundColourId, juce::Colours::black);
    rateSlider.setRange (SlowScopeModel::minRate, SlowScopeModel::maxRate, 1.0);
    rateSlider.setValue (SlowScopeModel::defaultRate, juce::dontSendNotification);
    rateSlider.setDoubleClickReturnValue (true, SlowScopeModel::defaultRate);
    rateSlider.setWantsKeyboardFocus (false);
    rateSlider.setMouseClickGrabsKeyboardFocus (false);
    rateSlider.onValueChange = [this] { setRate (juce::roundToInt (rateSlider.getValue()), juce::sendNotification); };

    addAndMakeVisible (slowButton);
    for (juce::Component* part : { static_cast<juce::Component*> (&pauseButton), static_cast<juce::Component*> (&stepButton),
                                   static_cast<juce::Component*> (&pinButton), static_cast<juce::Component*> (&rateSlider) })
        addChildComponent (part);

    setWantsKeyboardFocus (false);
    setInterceptsMouseClicks (false, true);   // off: only the [SLOW] button takes clicks
    refreshControls();
}

void SlowScope::setSlow (bool on, juce::NotificationType notification)
{
    slowButton.setToggleState (on, juce::dontSendNotification);
    if (slowOn == on)
        return;
    slowOn = on;
    model.reset();   // a fresh view runs: PAUSE and PIN are not kept
    pauseButton.setToggleState (false, juce::dontSendNotification);
    pinButton.setToggleState (false, juce::dontSendNotification);
    pathsFor = -1;
    currentPath.clear();
    ghostPath.clear();
    setOpaque (on);
    setInterceptsMouseClicks (on, true);
    refreshControls();
    if (auto* parent = getParentComponent())
        parent->repaint();   // the scope's own trace comes back (or goes)
    repaint();
    if (notification != juce::dontSendNotification && onSlowChanged != nullptr)
        onSlowChanged (on);
}

void SlowScope::setRate (int hz, juce::NotificationType notification)
{
    const int before = model.getRate();
    model.setRate (hz);
    rateSlider.setValue (model.getRate(), juce::dontSendNotification);
    if (model.getRate() == before)
        return;
    repaint();   // the readout
    if (notification != juce::dontSendNotification && onRateChanged != nullptr)
        onRateChanged (model.getRate());
}

void SlowScope::update (const HeardCycle::Frame* heard, float noteHz, bool cycleSource, double nowMs)
{
    if (! slowOn)
        return;

    bool changed = false;
    if (heard != nullptr && cycleSource)
        model.push (*heard, nowMs);
    changed = model.advance (nowMs) || changed;

    const bool note = model.hasNote (nowMs);
    if (note != noteShown || cycleSource != cycleSourceShown)
    {
        noteShown = note;
        cycleSourceShown = cycleSource;
        refreshControls();
        changed = true;
    }
    if (noteHz != shownNoteHz)
    {
        shownNoteHz = noteHz;
        refreshControls();   // RATE's tooltip names the note's Hz
        changed = true;
    }
    if (model.getLatchCount() != pathsFor)
    {
        rebuildPaths();
        changed = true;
    }
    if (changed)
        repaint();
}

SlowScope::Shown SlowScope::getShown() const noexcept
{
    if (! slowOn)               return Shown::off;
    if (! cycleSourceShown)     return Shown::noCycleSource;
    if (! noteShown)            return Shown::noNote;
    return model.isPaused() ? Shown::paused : Shown::running;
}

juce::String SlowScope::getCaption() const
{
    if (! slowOn)                  return {};
    if (! cycleSourceShown)        return noCycleCaption;
    return model.isPaused() ? pausedCaption : runningCaption;
}

void SlowScope::refreshControls()
{
    for (juce::Component* part : { static_cast<juce::Component*> (&pauseButton), static_cast<juce::Component*> (&stepButton),
                                   static_cast<juce::Component*> (&pinButton), static_cast<juce::Component*> (&rateSlider) })
    {
        part->setVisible (slowOn);
        part->setAlpha (noteShown && cycleSourceShown ? 1.0f : dimmedControls);
    }
    stepButton.setEnabled (model.isPaused());

    juce::String rateTip ("RATE: cycles drawn a second (1-20)");
    if (shownNoteHz > 0.0f)
        rateTip << ". The sound itself still plays at " << neon::formatHz (shownNoteHz);
    rateSlider.setTooltip (rateTip);
    setDescription (getCaption());
}

void SlowScope::resized()
{
    slowButton.setBounds (Design::local (Design::slowButton));
    pauseButton.setBounds (Design::local (Design::pause));
    stepButton.setBounds (Design::local (Design::step));
    pinButton.setBounds (Design::local (Design::pin));
    rateSlider.setBounds (Design::local (Design::rate));
    rebuildPaths();
}

void SlowScope::rebuildPaths()
{
    const auto* cycle = model.current();
    const auto* ghost = model.ghost();
    if (model.getLatchCount() != pathsFor)   // a new cycle: the range follows it (slow release)
    {
        float peak = 0.0f;
        if (cycle != nullptr) peak = juce::jmax (peak, SlowScopeModel::peakOf (*cycle));
        if (ghost != nullptr) peak = juce::jmax (peak, SlowScopeModel::peakOf (*ghost));
        range = juce::jmax (peak, range * 0.92f, 0.02f);
        pathsFor = model.getLatchCount();
    }
    currentPath = cycle != nullptr ? pathOf (*cycle) : juce::Path();
    ghostPath = ghost != nullptr ? pathOf (*ghost) : juce::Path();
}

juce::Path SlowScope::pathOf (const HeardCycle::Frame& frame) const
{
    juce::Path path;
    std::array<float, HeardCycle::numBins> v {};
    if (! SlowScopeModel::filledValues (frame, v))
        return path;
    const auto wave = localF (Design::wave);
    const float mid = wave.getCentreY(), yScale = wave.getHeight() * 0.45f / range;
    constexpr int n = HeardCycle::numBins;
    for (int k = 0; k < n; ++k)
    {
        const float x = wave.getX() + wave.getWidth() * ((float) k + 0.5f) / (float) n;
        const float y = mid - juce::jlimit (-1.1f * range, 1.1f * range, v[(size_t) k]) * yScale;
        if (k == 0) path.startNewSubPath (x, y);
        else        path.lineTo (x, y);
    }
    return path;
}

float SlowScope::yAt (const HeardCycle::Frame& frame, float position) const
{
    std::array<float, HeardCycle::numBins> v {};
    const auto wave = localF (Design::wave);
    if (! SlowScopeModel::filledValues (frame, v))
        return wave.getCentreY();
    constexpr int n = HeardCycle::numBins;
    const float at = juce::jlimit (0.0f, (float) (n - 1), position * (float) n - 0.5f);
    const int k = juce::jlimit (0, n - 2, (int) at);
    const float value = v[(size_t) k] + (v[(size_t) k + 1] - v[(size_t) k]) * (at - (float) k);
    return wave.getCentreY() - juce::jlimit (-1.1f * range, 1.1f * range, value) * wave.getHeight() * 0.45f / range;
}

void SlowScope::paint (juce::Graphics& g)
{
    if (! slowOn)
        return;   // the scope draws itself; only the [SLOW] button shows

    backdrop.paint (g, getLocalBounds(), [this] (juce::Graphics& bg)
    {
        const auto bounds = getLocalBounds().toFloat();
        neon::drawPanel (bg, bounds, neon::cyan);
        neon::drawGraticule (bg, localF (Design::traceArea), neon::cyan, 8, 4);
        // CHOP's 16 steps: 15 faint ticks along the bottom of the wave area.
        const auto wave = localF (Design::wave);
        bg.setColour (neon::cyan.withAlpha (0.30f));
        for (int i = 1; i < chopSteps; ++i)
            bg.fillRect (juce::Rectangle<float> (std::round (wave.getX() + wave.getWidth() * (float) i / (float) chopSteps),
                                                 wave.getBottom() - 5.0f, 1.0f, 5.0f));
    });

    const auto wave = localF (Design::wave);
    const auto shown = getShown();
    const auto textColour = neon::phosphorOf (neon::cyan);

    neon::crt::drawGlowText (g, getCaption(), localF (Design::caption).withTrimmedLeft (2.0f), textColour.withAlpha (0.6f),
                             neon::font (11.0f), juce::Justification::centredLeft, 0.2f);
    if (shownNoteHz > 0.0f && shown != Shown::noCycleSource)
    {
        const int note = juce::roundToInt (12.0f * std::log2 (shownNoteHz / 440.0f)) + 69;
        const auto label = juce::MidiMessage::getMidiNoteName (note, true, true, 4) + "  " + neon::formatHz (shownNoteHz);
        neon::crt::drawGlowText (g, label, localF (Design::caption), textColour.withAlpha (0.8f),
                                 neon::font (12.0f), juce::Justification::topRight, 0.3f);
    }

    const auto centreText = [&] (const char* text)
    {
        neon::crt::drawGlowText (g, text, wave.withSizeKeepingCentre (wave.getWidth(), 20.0f), neon::crt::phosphorDim,
                                 neon::font (12.0f), juce::Justification::centred, 0.0f);
    };

    if (shown == Shown::noCycleSource)
    {
        centreText (noCycleText);
    }
    else if (shown == Shown::noNote)
    {
        if (! currentPath.isEmpty())
        {
            g.setColour (neon::cyan.withAlpha (0.25f));
            g.strokePath (currentPath, juce::PathStrokeType (1.1f));
        }
        centreText (noNoteText);
    }
    else
    {
        // The ghost: the pinned reference (amber) or the previous sweep ("before").
        if (const auto* ghost = model.ghost(); ghost != nullptr && ! ghostPath.isEmpty())
        {
            const bool pinned = model.isPinned();
            const auto hue = pinned ? neon::amber.withAlpha (0.55f) : neon::cyan.withAlpha (0.38f);
            g.setColour (hue);
            g.strokePath (ghostPath, juce::PathStrokeType (1.1f));
            const float labelY = juce::jlimit (wave.getY(), wave.getBottom() - 14.0f, yAt (*ghost, 1.0f) - 16.0f);
            g.setFont (neon::font (11.0f));
            g.drawText (pinned ? "pinned" : "before", juce::Rectangle<float> (wave.getRight() - 64.0f, labelY, 62.0f, 14.0f),
                        juce::Justification::centredRight, false);
        }

        if (const auto* cycle = model.current(); cycle != nullptr && ! currentPath.isEmpty())
        {
            const float beam = model.beamPosition();
            const float beamX = wave.getX() + wave.getWidth() * beam;
            {
                juce::Graphics::ScopedSaveState clip (g);
                g.reduceClipRegion (juce::Rectangle<float> (0.0f, 0.0f, beamX + 1.0f, (float) getHeight()).toNearestInt());
                neon::strokeGlow (g, currentPath, neon::cyan, 1.6f);
            }
            if (shown == Shown::running && beam < 1.0f)
            {
                g.setColour (neon::cyan.withAlpha (0.05f));
                g.fillRect (juce::Rectangle<float> (beamX - 3.0f, wave.getY(), 6.0f, wave.getHeight()));
                g.setColour (neon::cyan.withAlpha (0.12f));
                g.fillRect (juce::Rectangle<float> (beamX - 0.5f, wave.getY(), 1.0f, wave.getHeight()));
                neon::drawPhosphorDot (g, { beamX, yAt (*cycle, beam) }, neon::cyan, 4.5f);
            }
        }
    }

    paintBar (g);
}

void SlowScope::paintBar (juce::Graphics& g) const
{
    const auto bar = localF (Design::bar);
    g.setColour (neon::displayInset.withAlpha (0.88f));   // the trace never runs through the controls
    g.fillRect (bar);
    g.setColour (neon::cyan.withAlpha (0.25f));
    g.fillRect (bar.withHeight (1.0f));

    const float labelAlpha = noteShown && cycleSourceShown ? 1.0f : dimmedControls;
    neon::crt::drawGlowText (g, "RATE", localF (Design::rateLabel), neon::phosphorOf (neon::cyan).withMultipliedAlpha (labelAlpha),
                             neon::font (11.0f, true), juce::Justification::centredLeft, 0.2f * labelAlpha);
    neon::crt::drawGlowText (g, juce::String (model.getRate()) + " Hz", localF (Design::readout),
                             neon::crt::phosphor.withMultipliedAlpha (labelAlpha), neon::font (12.0f),
                             juce::Justification::centredRight, 0.0f);
}
