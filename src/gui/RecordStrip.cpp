// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/RecordStrip.h"
#include "gui/NeonStyle.h"
#include "gui/CrtTheme.h"
#include "state/TakeFiles.h"

namespace
{
    /** A colour pushed 35% of the way to white: the mock-ups' "lit". */
    juce::Colour lit (juce::Colour c)   { return c.interpolatedWith (juce::Colours::white, 0.35f); }

    int secondsLeft (double used, double limit)   { return juce::jmax (0, (int) std::ceil (limit - used - 1.0e-9)); }

    /** 0..1 on a 1 Hz cycle, from the wall clock (blink and pulse are opacity only, well under 3 Hz). */
    double phaseOfSecond()   { return std::fmod (juce::Time::getMillisecondCounterHiRes() * 0.001, 1.0); }

    const juce::Colour meterGreen { 0xff8dffd0 }, meterAmber { 0xffffd28a }, meterRed { 0xffff7a7a };   // LevelMeter's
}

RecordStrip::RecordStrip()
{
    setTitle ("Recording");
    setWantsKeyboardFocus (false);
    setOpaque (true);   // over the logo: its glow must not show through

    button.setColour (juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    button.setWantsKeyboardFocus (false);
    button.setMouseClickGrabsKeyboardFocus (false);
    addAndMakeVisible (button);
    button.setBounds (buttonArea());
    updateButton();
    setVisible (false);
}

void RecordStrip::show (State s, double secondsUsed, double maxSeconds, const juce::String& detail, const juce::String& failTooltip)
{
    const bool changed = s != state || ! juce::exactlyEqual (secondsUsed, used) || detail != detailText;
    state = s;
    used = secondsUsed;
    limit = maxSeconds;
    detailText = detail;
    setVisible (state != State::hidden);
    updateButton();
    if (state == State::failed)
        setTooltip (failTooltip);
    if (changed)
        updateText();
    if (isVisible())
        repaint();   // the blink and the pulse follow the clock: one repaint per tick of the editor's timer
}

void RecordStrip::setLevels (float peakLeft, float peakRight)
{
    const float peaks[2] { peakLeft, peakRight };
    for (int ch = 0; ch < 2; ++ch)
    {
        const float db = juce::jmax (meterFloorDb, juce::Decibels::gainToDecibels (peaks[ch], meterFloorDb));
        meterDb[ch] = db >= meterDb[ch] ? db : juce::jmax (db, meterDb[ch] - 1.5f);   // ~45 dB/s fall at 30 Hz
    }
}

juce::String RecordStrip::getStatusText() const
{
    switch (state)
    {
        case State::armed:     return "play to start";
        case State::recording: return takes::formatMinutes ((double) secondsLeft (used, limit)) + " left";
        case State::tail:      return "release tail";
        case State::take:      return takes::formatMinutes (used) + " taken";
        case State::saving:    return "saving...";
        case State::saved:     return takes::formatMinutes (used) + " take";
        case State::failed:    return detailText;
        case State::hidden:    break;
    }
    return {};
}

void RecordStrip::updateButton()
{
    const bool stop = state == State::armed || state == State::recording || state == State::tail;
    const bool showFile = state == State::saved;
    button.setVisible (stop || showFile);
    if (stop)
    {
        button.setButtonText ("STOP");
        button.setTitle ("Stop recording");
        button.setTooltip (state == State::tail ? "Stop now: cut the release tail"
                                                : "Stop recording; the release tail is kept up to 1:00");
        button.setColour (juce::TextButton::textColourOffId, neon::red.withAlpha (0.9f));
        button.setColour (juce::ComboBox::outlineColourId,   neon::red.withAlpha (0.8f));
    }
    else if (showFile)
    {
        button.setButtonText ("SHOW");
        button.setTitle ("Show the recording");
        button.setTooltip ("Show the WAV in its folder");
        button.setColour (juce::TextButton::textColourOffId, neon::cyan.withAlpha (0.85f));
        button.setColour (juce::ComboBox::outlineColourId,   neon::cyan.withAlpha (0.7f));
    }
}

void RecordStrip::updateText()
{
    const int left = secondsLeft (used, limit);
    switch (state)
    {
        case State::armed:
            setTooltip ("Armed: the take starts with the first note you play or when the sequencer starts");
            break;
        case State::recording:
            setTooltip ("Recording what NeonSynth plays: " + takes::formatMinutes ((double) left) + " left of "
                        + takes::formatMinutes (limit) + ". Stop: [STOP] or the ? menu");
            break;
        case State::tail:
            setTooltip ("Recording the release tail, until it dies away or 1:00. [STOP] cuts it");
            break;
        case State::take:
        case State::saving:
        case State::saved:
            setTooltip ({});
            break;
        case State::failed:
        case State::hidden:
            break;
    }

    // Accessibility: the visible line, changed once a second.
    const int second = (int) std::floor (used);
    if (second != shownSecond || state != describedState)
    {
        shownSecond = second;
        describedState = state;
        juce::String description;
        switch (state)
        {
            case State::armed:     description = "Recording armed, play to start"; break;
            case State::recording: description = "Recording, " + juce::String (left) + " seconds left"; break;
            case State::tail:      description = "Recording the release tail"; break;
            case State::take:      description = "Recording taken, " + juce::String ((int) used) + " seconds"; break;
            case State::saving:    description = "Saving the recording"; break;
            case State::saved:     description = "Recording saved"; break;
            case State::failed:    description = "Recording not saved: " + detailText; break;
            case State::hidden:    break;
        }
        setDescription (description);
        if (auto* handler = getAccessibilityHandler())
            handler->notifyAccessibilityEvent (juce::AccessibilityEvent::valueChanged);
    }
}

std::unique_ptr<juce::AccessibilityHandler> RecordStrip::createAccessibilityHandler()
{
    return std::make_unique<juce::AccessibilityHandler> (*this, juce::AccessibilityRole::staticText);
}

void RecordStrip::paint (juce::Graphics& g)
{
    namespace crt = neon::crt;
    const auto plate = getLocalBounds().toFloat();
    g.fillAll (neon::background);
    g.setColour (neon::displayInset);
    g.fillRoundedRectangle (plate, 3.0f);

    float outline = 0.40f;
    auto edge = neon::red;
    switch (state)
    {
        case State::armed:     outline = 0.35f; break;
        case State::recording: outline = 0.65f; break;
        case State::tail:      outline = 0.55f; break;
        case State::saved:     edge = neon::cyan;  outline = 0.45f; break;
        case State::failed:    edge = neon::amber; outline = 0.45f; break;
        case State::take:
        case State::saving:
        case State::hidden:    break;
    }
    g.setColour (edge.withAlpha (outline));
    g.drawRoundedRectangle (plate.reduced (0.5f), 3.0f, 1.0f);

    // The dot, centre (13, 11), r 5.
    const juce::Point<float> centre { 13.0f, 11.0f };
    constexpr float r = 5.0f;
    const double phase = phaseOfSecond();
    const auto f12  = neon::font (12.0f);
    const auto f12b = neon::font (12.0f, true);
    if (state == State::armed)
    {
        if (phase < 0.5)   // on 0.5 s, off 0.5 s
        {
            g.setColour (neon::red.withAlpha (0.85f));
            g.drawEllipse (juce::Rectangle<float> (2 * r, 2 * r).withCentre (centre), 1.4f);
        }
    }
    else if (state == State::recording || state == State::tail)
    {
        const float pulse = 0.7f + 0.3f * (float) (0.5 + 0.5 * std::cos (juce::MathConstants<double>::twoPi * phase));
        g.setColour (neon::red.withAlpha (0.18f * pulse));
        g.fillEllipse (juce::Rectangle<float> (16.0f, 16.0f).withCentre (centre));
        g.setColour (neon::red.withAlpha (pulse));
        g.fillEllipse (juce::Rectangle<float> (2 * r, 2 * r).withCentre (centre));
    }
    else if (state == State::take || state == State::saving)
    {
        g.setColour (neon::red.withAlpha (0.5f));
        g.fillEllipse (juce::Rectangle<float> (2 * r, 2 * r).withCentre (centre));
    }
    else if (state == State::saved || state == State::failed)
    {
        const auto colour = state == State::saved ? neon::phosphorOf (neon::cyan) : neon::amber;
        crt::drawGlowText (g, state == State::saved ? juce::String::fromUTF8 ("\xe2\x9c\x93") : juce::String ("!"),
                           juce::Rectangle<float> (16.0f, 16.0f).withCentre (centre), colour,
                           neon::font (13.0f, true), juce::Justification::centred, 0.3f);
    }

    // REC (22, 2, 26, 18) and the status (50, 2, 102, 18); SAVED / NOT SAVED and its text.
    const juce::Rectangle<float> word { 22.0f, 2.0f, 26.0f, 18.0f }, status { 50.0f, 2.0f, 102.0f, 18.0f };
    if (state == State::saved || state == State::failed)
    {
        const bool saved = state == State::saved;
        const juce::String label = saved ? "SAVED" : "NOT SAVED";
        const auto colour = saved ? neon::phosphorOf (neon::cyan) : neon::amber;
        crt::drawGlowText (g, label, word.withWidth (120.0f), colour, f12b, juce::Justification::centredLeft, 0.25f);
        const float w = juce::GlyphArrangement::getStringWidth (f12b, label) + 6.0f;
        g.setFont (f12);
        g.setColour (saved ? crt::phosphor : neon::amber);
        g.drawText (getStatusText(), juce::Rectangle<float> (word.getX() + w, word.getY(), 152.0f - w, word.getHeight()),
                    juce::Justification::centredLeft, true);
    }
    else if (state != State::hidden)
    {
        const float recAlpha = state == State::armed ? 0.6f : (state == State::recording || state == State::tail) ? 1.0f : 0.55f;
        crt::drawGlowText (g, "REC", word, lit (neon::red).withAlpha (recAlpha), f12b, juce::Justification::centredLeft,
                           (state == State::recording || state == State::tail) ? 0.25f : 0.0f);
        auto colour = crt::phosphor;
        if (state == State::armed || state == State::saving)
            colour = crt::phosphorDim;
        else if (state == State::recording && secondsLeft (used, limit) <= 10)
            colour = neon::amber;
        g.setFont (f12);
        g.setColour (colour);
        g.drawText (getStatusText(), status, juce::Justification::centredLeft, true);
    }

    // The meter, L (22, 23, 128, 3) and R (22, 28, 128, 3): 32 blocks of 3 + 1, -60..0 dBFS.
    if (state == State::armed || state == State::recording || state == State::tail || state == State::take || state == State::saving)
    {
        const float alpha = (state == State::take || state == State::saving) ? 0.45f : 1.0f;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < meterBlocks; ++i)
            {
                const float mid = meterFloorDb - meterFloorDb * ((float) i + 0.5f) / (float) meterBlocks;
                const auto colour = mid >= -2.0f ? meterRed : mid >= -12.0f ? meterAmber : meterGreen;
                const bool on = mid <= meterDb[ch];
                g.setColour (colour.withAlpha ((on ? 0.9f : 0.10f) * alpha));
                g.fillRect (juce::Rectangle<float> (22.0f + 4.0f * (float) i, ch == 0 ? 23.0f : 28.0f, 3.0f, 3.0f));
            }
    }

    // Progress (1, 34, 202 x used/limit, 1): time used of the 1:00 limit.
    if ((state == State::recording || state == State::tail || state == State::take || state == State::saving) && limit > 0.0)
    {
        g.setColour (neon::red.withAlpha (0.7f));
        g.fillRect (juce::Rectangle<float> (1.0f, 34.0f, 202.0f * (float) juce::jlimit (0.0, 1.0, used / limit), 1.0f));
    }
}
