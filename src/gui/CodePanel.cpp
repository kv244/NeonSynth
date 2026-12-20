// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/CodePanel.h"
#include "gui/NeonStyle.h"
#include "gui/CrtTheme.h"
#include "gui/CrtFrame.h"
#include "plugin/MidiLearn.h"

namespace cp = neon::codepanel;

namespace
{
    double now()   { return juce::Time::getMillisecondCounterHiRes() * 0.001; }

    float textWidth (const juce::Font& font, const juce::String& text)
    {
        return juce::GlyphArrangement::getStringWidth (font, text);
    }

    juce::String parameterIdOf (juce::AudioProcessorParameter* p)
    {
        if (auto* withId = dynamic_cast<juce::AudioProcessorParameterWithID*> (p))
            return withId->paramID;
        return {};
    }
}

CodePanel::CodePanel (juce::AudioProcessor& p, MidiLearn* learn)
    : processor (p), midiLearn (learn)
{
    setInterceptsMouseClicks (true, false);
    setWantsKeyboardFocus (false);
    setMouseClickGrabsKeyboardFocus (false);
    setVisible (false);
    setTitle ("Code panel");
    for (auto* param : processor.getParameters())
        param->addListener (this);
    if (midiLearn != nullptr)
        seenMoveCount = midiLearn->getMoveCount();
    startTimerHz (timerHz);
}

CodePanel::~CodePanel()
{
    for (auto* param : processor.getParameters())
        param->removeListener (this);
}

juce::String CodePanel::versionString()   { return NEONSYNTH_VERSION_STRING; }

juce::Colour CodePanel::hueFor (const juce::String& id)
{
    const auto starts = [&id] (std::initializer_list<const char*> prefixes)
    {
        for (auto* prefix : prefixes)
            if (id.startsWith (prefix))
                return true;
        return false;
    };
    if (starts ({ "fb", "feedbackVel", "lfoFeedback" }))
        return neon::hot;                     // the FEEDBACK page
    if (starts ({ "chorus", "echo", "reverb" }))
        return neon::violet;                  // the FX page
    if (starts ({ "filter", "cutoff", "gr", "at" }) && id != "attack")
        return neon::magenta;                 // FILTER, the GRAIN page and TOUCH (aftertouch)
    if (starts ({ "attack", "decay", "sustain", "release", "pitchEnv", "pitchVel", "ampVel", "seq", "chord", "hold" }))
        return neon::amber;                   // ENVELOPE and the SEQUENCER
    if (starts ({ "lfo", "bendRange", "vibrato", "glide", "legato" }))
        return neon::green;                   // MODULATION
    return neon::cyan;                        // SOURCE and OUTPUT
}

void CodePanel::setOn (bool shouldBeOn)
{
    on = shouldBeOn;
    if (! on)
        hideNow();
}

void CodePanel::parameterGestureChanged (int parameterIndex, bool starting)
{
    if (starting)
    {
        gestureParameter.store (parameterIndex, std::memory_order_relaxed);
        gestureHeld.store (true, std::memory_order_relaxed);
        gestureCount.fetch_add (1, std::memory_order_release);
    }
    else if (gestureParameter.load (std::memory_order_relaxed) == parameterIndex)
    {
        gestureHeld.store (false, std::memory_order_relaxed);
        gestureCount.fetch_add (1, std::memory_order_release);   // the end of a change restarts the hold
    }
}

void CodePanel::showFor (int parameterIndex)
{
    if (! on)
        return;
    const auto& params = processor.getParameters();
    if (parameterIndex < 0 || parameterIndex >= params.size())
        return;
    const auto found = cp::find (parameterIdOf (params[parameterIndex]));
    if (! found)
        return;   // never an empty panel

    if (parameterIndex != shown)
    {
        shown = parameterIndex;
        entry = found;
        value = {};
        refreshValue();
        layOutRows();
    }
    changed = true;   // the timer's clock starts the hold
    if (alpha < 1.0f && ! fadingIn)
        fadingIn = true;
    setVisible (true);
}

void CodePanel::hideNow()
{
    fadingIn = false;
    setAlpha (0.0f);
    setVisible (false);
    shown = -1;
    entry = {};
    hovered = linkHovered = false;
}

void CodePanel::refreshValue()
{
    if (shown < 0 || ! entry)
        return;
    auto* param = processor.getParameters()[shown];
    const auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param);
    const float real = ranged != nullptr ? ranged->convertFrom0to1 (ranged->getValue()) : param->getValue();
    const auto newValue = cp::codeValue (*entry.binding, real);
    // The readout beside it, where the code's value is not what the knob says: a choice's name,
    // a percentage or milliseconds the code holds as 0..1 or seconds, decibels it turns to gain.
    juce::String newReadout;
    const auto id = parameterIdOf (param);
    const auto trimmed = [] (double v, int decimals) { return juce::String (v, decimals).trimCharactersAtEnd ("0").trimCharactersAtEnd ("."); };
    if (entry.binding->kind == cp::Kind::index)
        newReadout = param->getCurrentValueAsText();
    else if (entry.binding->kind == cp::Kind::real && entry.binding->scale == 0.01f)
        newReadout = trimmed (real, 1) + "%";
    else if (entry.binding->kind == cp::Kind::real && entry.binding->scale == 0.001f)
        newReadout = trimmed (real, 1) + " ms";
    else if (id == "gain")
        newReadout = trimmed (real, 1) + " dB";
    if (newValue != value || newReadout != readout)
    {
        const bool relayout = newValue.length() != value.length();
        value = newValue;
        readout = newReadout;
        if (relayout)
            layOutRows();
        else
            for (auto& row : rows)
                for (auto& piece : row.pieces)
                    if (piece.isValue)
                        piece.text = value;
        repaint();
    }
}

void CodePanel::setBottom (int newBottom)
{
    if (std::exchange (bottom, newBottom) != newBottom && getHeight() > 0)
        setTopLeftPosition (left, bottom - getHeight());
}

void CodePanel::layOutRows()
{
    rows = cp::layOut (entry, value);
    const int count = juce::jlimit (2, cp::maxRows, (int) rows.size());
    const int h = 30 + headerHeight + rowHeight * count;   // 52 + 14 x rows
    setBounds (left, bottom - h, width, h);
    repaint();
}

void CodePanel::setAlpha (float a)
{
    if (a != alpha)
    {
        alpha = a;
        Component::setAlpha (a);
    }
}

void CodePanel::timerCallback()   { tick (now()); }

void CodePanel::tick (double t)
{
    // A learnt controller moved a knob.
    if (midiLearn != nullptr)
    {
        const int moves = midiLearn->getMoveCount();
        if (moves != seenMoveCount)
        {
            seenMoveCount = moves;
            if (midiLearn->getArmed() < 0)
                showFor (midiLearn->getLastMovedParameter());
        }
        if (midiLearn->getArmed() >= 0 && isVisible())
            hideNow();   // learning: the overlay has the window
    }

    // A control's gesture began or ended.
    const int gestures = gestureCount.load (std::memory_order_acquire);
    if (gestures != seenGestureCount)
    {
        seenGestureCount = gestures;
        const int index = gestureParameter.load (std::memory_order_relaxed);
        const bool learning = midiLearn != nullptr && midiLearn->getArmed() >= 0;
        if (! learning && ! (ignoreGesture && ignoreGesture (index)))
            showFor (index);
    }

    if (! isVisible())
        return;
    if (std::exchange (changed, false))
        lastChange = t;
    if (std::exchange (leftHover, false))
        hoverLeft = t;
    if (gestureHeld.load (std::memory_order_relaxed) && gestureParameter.load (std::memory_order_relaxed) == shown)
        lastChange = t;   // a knob held still keeps it up
    refreshValue();

    const float step = 1.0f / (float) timerHz;
    if (fadingIn)
    {
        setAlpha (juce::jmin (1.0f, alpha + step / (float) fadeInSeconds));
        fadingIn = alpha < 1.0f;
        return;
    }
    if (hovered)
    {
        setAlpha (1.0f);
        return;
    }
    const double holdUntil = juce::jmax (lastChange + holdSeconds, hoverLeft + hoverReleaseSeconds);
    if (t < holdUntil)
    {
        setAlpha (1.0f);
        return;
    }
    setAlpha (juce::jmax (0.0f, alpha - step / (float) fadeOutSeconds));
    if (alpha <= 0.0f)
        hideNow();
}

juce::String CodePanel::getUrl() const
{
    return entry ? cp::sourceUrl (*entry.block, versionString()) : juce::String();
}

juce::Rectangle<int> CodePanel::getLinkArea() const
{
    return { 8, getHeight() - 22, 380, 18 };
}

void CodePanel::mouseEnter (const juce::MouseEvent&)
{
    hovered = true;
    setAlpha (1.0f);
    fadingIn = false;
}

void CodePanel::mouseExit (const juce::MouseEvent&)
{
    hovered = false;
    leftHover = true;
    if (linkHovered)
    {
        linkHovered = false;
        setMouseCursor (juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void CodePanel::mouseMove (const juce::MouseEvent& e)
{
    const bool overLink = getLinkArea().contains (e.getPosition());
    if (overLink != linkHovered)
    {
        linkHovered = overLink;
        setMouseCursor (overLink ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        setTooltip (overLink ? getUrl() : juce::String());
        repaint();
    }
}

void CodePanel::mouseUp (const juce::MouseEvent& e)
{
    if (entry && getLinkArea().contains (e.getPosition()) && ! e.mouseWasDraggedSinceMouseDown())
        openUrl (juce::URL (getUrl()));
}

void CodePanel::paint (juce::Graphics& g)
{
    if (! entry)
        return;
    namespace crt = neon::crt;
    auto* param = processor.getParameters()[shown];
    const auto id = parameterIdOf (param);
    const auto hue = hueFor (id);
    const auto bounds = getLocalBounds().toFloat();

    // The plate: the display's glass, opaque (a bright trace or the scope's caption would show
    // through even at 94%), with the section's edge.
    g.setColour (neon::displayInset);
    g.fillRect (bounds);
    neon::drawPanel (g, bounds, hue);

    const auto small = neon::font (12.0f), bold = neon::font (12.0f, true), tiny = neon::font (11.0f);
    const float w = bounds.getWidth();

    // Header: the control's name, "the code behind it", and identifier -> [value] (readout).
    const auto name = param->getName (40).toUpperCase();
    crt::drawGlowText (g, name, { 8.0f, 0.0f, w - 16.0f, (float) headerHeight }, crt::frame::lit (hue), bold,
                       juce::Justification::centredLeft, 0.22f);
    const float nameW = textWidth (bold, name);
    g.setFont (small);
    g.setColour (crt::phosphorDim);
    g.drawText ("the code behind it", juce::Rectangle<float> (16.0f + nameW, 0.0f, 160.0f, (float) headerHeight),
                juce::Justification::centredLeft, false);

    const auto ident = juce::String (entry.binding->identifier);
    const auto readoutText = readout.isNotEmpty() ? " (" + readout + ")" : juce::String();
    float x = w - 8.0f - textWidth (small, readoutText);
    g.setColour (crt::phosphorDim);
    g.drawText (readoutText, juce::Rectangle<float> (x, 0.0f, w, (float) headerHeight), juce::Justification::centredLeft, false);
    const float chipW = textWidth (small, value) + 6.0f;
    x -= chipW;
    const auto chip = juce::Rectangle<float> (x, 4.0f, chipW, (float) headerHeight - 8.0f);
    g.setColour (hue.withAlpha (0.18f));
    g.fillRect (chip);
    g.setColour (hue.withAlpha (0.50f));
    g.drawRect (chip, 1.0f);
    crt::drawGlowText (g, value, chip, neon::phosphorOf (hue), small, juce::Justification::centred, 0.35f);
    const auto arrow = juce::String::fromUTF8 (" \xe2\x86\x92 ");
    x -= textWidth (small, arrow);
    g.setColour (crt::phosphorDim);
    g.drawText (arrow, juce::Rectangle<float> (x, 0.0f, 40.0f, (float) headerHeight), juce::Justification::centredLeft, false);
    const float identW = textWidth (small, ident);
    x -= identW;
    g.setColour (crt::frame::lit (hue).withAlpha (0.9f));
    g.drawText (ident, juce::Rectangle<float> (x, 0.0f, identW + 2.0f, (float) headerHeight), juce::Justification::centredLeft, false);

    g.setColour (hue.withAlpha (0.25f));
    g.fillRect (juce::Rectangle<float> (8.0f, (float) headerHeight, w - 16.0f, 1.0f));

    // The code: line numbers in the gutter, the value as a chip wherever the identifier stood.
    const int shownRows = juce::jmin ((int) rows.size(), cp::maxRows);
    for (int i = 0; i < shownRows; ++i)
    {
        const auto& row = rows[(size_t) i];
        const float y = (float) (headerHeight + 4 + rowHeight * i);
        g.setFont (tiny);
        if (row.lineNumber > 0)
        {
            g.setColour (crt::phosphorDim.withAlpha (0.7f));
            g.drawText (juce::String (row.lineNumber), juce::Rectangle<float> (8.0f, y, 26.0f, (float) rowHeight),
                        juce::Justification::centredRight, false);
        }
        else
        {
            g.setColour (crt::phosphorDim.withAlpha (0.5f));
            g.drawText (juce::String::fromUTF8 ("\xe2\x86\xaa"), juce::Rectangle<float> (8.0f, y, 26.0f, (float) rowHeight),
                        juce::Justification::centredRight, false);
        }

        float cx = 38.0f;
        bool inComment = false;
        for (const auto& piece : row.pieces)
        {
            const float pw = textWidth (small, piece.text);
            const juce::Rectangle<float> area (cx, y, pw + 2.0f, (float) rowHeight);
            if (piece.isValue)
            {
                g.setColour (hue.withAlpha (0.18f));
                g.fillRect (area.withTrimmedTop (1.0f).withTrimmedBottom (1.0f).withWidth (pw));
                g.setColour (hue.withAlpha (0.50f));
                g.drawRect (area.withTrimmedTop (1.0f).withTrimmedBottom (1.0f).withWidth (pw), 1.0f);
                crt::drawGlowText (g, piece.text, area, neon::phosphorOf (hue), small, juce::Justification::centredLeft, 0.35f);
            }
            else
            {
                // From "//" to the end of the line: a comment, dimmer.
                const int comment = inComment ? 0 : piece.text.indexOf ("//");
                g.setFont (small);
                if (comment < 0)
                {
                    g.setColour (crt::phosphor.withAlpha (0.92f));
                    g.drawText (piece.text, area, juce::Justification::centredLeft, false);
                }
                else
                {
                    const auto code = piece.text.substring (0, comment), rest = piece.text.substring (comment);
                    g.setColour (crt::phosphor.withAlpha (0.92f));
                    g.drawText (code, area, juce::Justification::centredLeft, false);
                    g.setColour (crt::phosphorDim.withAlpha (0.9f));
                    g.drawText (rest, area.withTrimmedLeft (textWidth (small, code)), juce::Justification::centredLeft, false);
                    inComment = true;
                }
            }
            cx += pw;
        }
    }

    // The link and the hint.
    const auto link = juce::String::fromUTF8 ("\xe2\x86\x97 ") + entry.block->file + "  L" + juce::String (entry.block->first)
                    + "-L" + juce::String (entry.block->last) + "  @ v" + versionString();
    const auto linkArea = getLinkArea().toFloat();
    const float linkW = textWidth (small, link);
    if (linkHovered)
    {
        g.setColour (neon::cyan.withAlpha (0.10f));
        g.fillRect (linkArea.withWidth (linkW + 4.0f));
        crt::drawGlowText (g, link, linkArea, neon::phosphorOf (neon::cyan), small, juce::Justification::centredLeft, 0.3f);
        g.fillRect (juce::Rectangle<float> (linkArea.getX(), linkArea.getBottom() - 2.0f, linkW, 1.0f));
    }
    else
    {
        g.setFont (small);
        g.setColour (neon::cyan.withAlpha (0.85f));
        g.drawText (link, linkArea, juce::Justification::centredLeft, false);
    }
    g.setFont (tiny);
    g.setColour (crt::phosphorDim.withAlpha (0.8f));
    g.drawText ("hover to keep", juce::Rectangle<float> (w - 120.0f, linkArea.getY(), 112.0f, linkArea.getHeight()),
                juce::Justification::centredRight, false);
}

std::unique_ptr<juce::AccessibilityHandler> CodePanel::createAccessibilityHandler()
{
    struct Handler : juce::AccessibilityHandler
    {
        explicit Handler (CodePanel& p)
            : juce::AccessibilityHandler (p, juce::AccessibilityRole::staticText), panel (p) {}
        juce::String getTitle() const override
        {
            return panel.shown >= 0 ? "Code behind " + panel.processor.getParameters()[panel.shown]->getName (40) : "Code panel";
        }
        juce::String getDescription() const override
        {
            if (! panel.entry)
                return {};
            return panel.value + ", " + juce::String (panel.entry.block->file) + " lines "
                 + juce::String (panel.entry.block->first) + " to " + juce::String (panel.entry.block->last) + ", " + panel.getUrl();
        }
        CodePanel& panel;
    };
    return std::make_unique<Handler> (*this);
}
