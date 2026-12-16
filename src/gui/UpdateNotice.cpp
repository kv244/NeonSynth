// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/UpdateNotice.h"
#include "gui/NeonStyle.h"

UpdateNotice::UpdateNotice (update::Settings s, update::Checker::Fetch fetch)
    : settings (std::move (s)), checker (std::move (fetch))
{
    setTitle ("Update notice");
    setWantsKeyboardFocus (false);
    setInterceptsMouseClicks (false, true);

    downloadButton.setClickingTogglesState (false);
    downloadButton.setToggleState (true, juce::dontSendNotification);   // drawn lit, like an "on" tab
    downloadButton.setColour (juce::TextButton::buttonOnColourId, neon::cyan.withAlpha (0.16f));
    downloadButton.setColour (juce::TextButton::textColourOnId,   neon::cyan);
    downloadButton.setColour (juce::ComboBox::outlineColourId,    neon::cyan.withAlpha (0.7f));
    downloadButton.setTooltip ("Open the release page in your browser");
    downloadButton.onClick = [this]
    {
        if (openPage)
            openPage (update::releasePageFor (latest));
        hide();
    };

    skipButton.setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
    skipButton.setColour (juce::TextButton::textColourOffId,  neon::amber.withAlpha (0.85f));
    skipButton.setColour (juce::ComboBox::outlineColourId,    neon::amber.withAlpha (0.6f));
    skipButton.setTooltip ("Do not show this version again");
    skipButton.onClick = [this]
    {
        settings.skip (latest);
        hide();
    };

    hideButton.setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
    hideButton.setColour (juce::TextButton::textColourOffId,  neon::crt::phosphorDim);
    hideButton.setColour (juce::ComboBox::outlineColourId,    neon::crt::phosphorDim.withAlpha (0.6f));
    hideButton.setTooltip ("Hide until NeonSynth starts again");
    hideButton.setTitle ("Hide update notice");
    hideButton.onClick = [this] { hide(); };

    for (auto* b : { &downloadButton, &skipButton, &hideButton })
    {
        b->setWantsKeyboardFocus (false);
        b->setMouseClickGrabsKeyboardFocus (false);
        addChildComponent (*b);
    }
    setVisible (false);
}

UpdateNotice::~UpdateNotice() = default;

bool UpdateNotice::checkAtStart()
{
    return settings.checksAtStart() && start (false);
}

bool UpdateNotice::checkNow()
{
    return start (true);
}

bool UpdateNotice::start (bool manual)
{
    return checker.start ([safe = juce::Component::SafePointer<UpdateNotice> (this), manual] (update::Outcome outcome)
                          {
                              if (safe != nullptr)
                                  safe->showOutcome (outcome, manual);
                          });
}

void UpdateNotice::showOutcome (const update::Outcome& outcome, bool manual)
{
    using Kind = update::Outcome::Kind;
    if (outcome.kind == Kind::newer && (manual || settings.shouldAnnounce (outcome.latest)))
    {
        latest = outcome.latest;
        downloadButton.setTitle ("Download NeonSynth v" + latest.toString());
        skipButton.setTitle ("Skip version " + latest.toString());
        show (State::newVersion, "NeonSynth v" + latest.toString() + " is out");
        return;
    }
    if (! manual || state == State::newVersion)
        return;   // at start, only a new version speaks; and a result line never covers the notice
    if (outcome.kind == Kind::failed)
        show (State::failed, "Could not reach GitHub");
    else
        show (State::current, "NeonSynth v" + update::currentVersion().toString() + " is the latest");
}

void UpdateNotice::show (State s, juce::String text)
{
    state = s;
    message = std::move (text);
    const bool notice = s == State::newVersion;
    for (auto* b : { &downloadButton, &skipButton, &hideButton })
        b->setVisible (notice);
    setInterceptsMouseClicks (false, notice);   // a result line lets clicks through to the scope
    setDescription (message);
    if (notice)
        stopTimer();
    else
        startTimer (resultSeconds * 1000);
    setAlpha (1.0f);
    setVisible (true);
    repaint();
}

void UpdateNotice::hide()
{
    stopTimer();
    state = State::hidden;
    message.clear();
    setVisible (false);
}

void UpdateNotice::timerCallback()
{
    hide();
}

void UpdateNotice::resized()
{
    // Relative to the plate (452, 136, 476, 30): the buttons 3 in from top and bottom, gaps of 4.
    downloadButton.setBounds (212, 3, 84, 24);
    skipButton.setBounds (300, 3, 140, 24);
    hideButton.setBounds (444, 3, 28, 24);
}

void UpdateNotice::paint (juce::Graphics& g)
{
    if (state == State::hidden)
        return;

    const bool notice = state == State::newVersion;
    const auto edge = state == State::current ? neon::cyan : neon::amber;
    const auto plate = (notice ? getLocalBounds() : getLocalBounds().withHeight (22)).toFloat();

    g.setColour (neon::displayInset.withAlpha (0.94f));
    g.fillRect (plate);
    g.setColour (edge.withAlpha (notice ? 0.55f : 0.45f));
    g.drawRect (plate, 1.0f);

    if (notice)
    {
        g.setColour (neon::amber.withAlpha (0.9f));
        g.fillRect (1.0f, 1.0f, 3.0f, plate.getHeight() - 2.0f);
        neon::crt::drawGlowText (g, message, { 10.0f, 0.0f, 198.0f, plate.getHeight() }, neon::crt::phosphor,
                                 neon::crt::displayFont (18.0f), juce::Justification::centredLeft, 0.3f);
    }
    else
    {
        g.setFont (neon::font (12.0f));
        g.setColour (state == State::failed ? neon::amber : neon::crt::phosphor.withAlpha (0.95f));
        g.drawText (message, plate.withTrimmedLeft (10.0f), juce::Justification::centredLeft, false);
    }
}
