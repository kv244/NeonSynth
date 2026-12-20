// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

// FIND and its scale map (v1.18.2): see ScaleFinder.h.

#include "gui/ScaleFinder.h"
#include "gui/CrtFrame.h"
#include "gui/NeonStyle.h"
#include "plugin/Harmony.h"

namespace
{
    using Scale = StepSequencer::Scale;
    constexpr int numKeys = 12, numRows = StepSequencer::numScales - 1;   // the map's columns and rows (SCALE less Off)

    // The map's layout, relative to its own top left (design rect (594, 408, 468, 276)).
    constexpr int mapWidth = 468, mapHeight = 276;
    constexpr int cellX0 = 132, cellY0 = 49, cellPitchX = 27, cellPitchY = 17, cellW = 26, cellH = 15;

    /** A key and scale row's bit in the map: row * 12 + key. */
    constexpr size_t cellBit (int row, int key) noexcept   { return (size_t) row * (size_t) numKeys + (size_t) key; }

    const char* const keyNames[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };   // KEY's menu
}

//==============================================================================
class ScaleFinder::Map : public juce::PopupMenu::CustomComponent,
                         private juce::Timer
{
public:
    explicit Map (ScaleFinder& f) : juce::PopupMenu::CustomComponent (false), finder (f)
    {
        setSize (mapWidth, mapHeight);
        startTimerHz (30);
    }

    void getIdealSize (int& w, int& h) override   { w = mapWidth; h = mapHeight; }

    void paint (juce::Graphics& g) override
    {
        using namespace neon::crt;
        const auto fits = scalesWith (finder.pitchClasses);
        const int count = (int) fits.count();

        // Header: FIND, the notes, how many scales have them.
        const juce::Rectangle<float> header (8.0f, 4.0f, 452.0f, 20.0f);
        drawGlowText (g, "FIND", header, frame::lit (neon::amber), neon::font (12.0f, true), juce::Justification::centredLeft, 0.22f);
        auto notesArea = header.withTrimmedLeft (44.0f);
        if (finder.pitchClasses == 0)
        {
            g.setColour (phosphorDim);
            g.setFont (neon::font (12.0f));
            g.drawText ("hold notes on the keyboard: the scales that have them all light up", notesArea, juce::Justification::centredLeft, false);
        }
        else
        {
            g.setColour (phosphor);
            g.setFont (neon::font (12.0f));
            g.drawText (finder.heldText, notesArea, juce::Justification::centredLeft, false);
            g.setColour (count > 0 ? phosphorDim : neon::amber);
            g.drawText (count > 0 ? juce::String (count) + (count == 1 ? " scale has them all" : " scales have them all")
                                  : juce::String ("no scale has them all"),
                        header, juce::Justification::centredRight, false);
        }
        g.setColour (neon::amber.withAlpha (0.25f));
        g.fillRect (8.0f, 26.0f, 452.0f, 1.0f);

        // Column heads: KEY's names.
        g.setFont (neon::font (11.0f));
        g.setColour (phosphorDim.withAlpha (0.9f));
        for (int k = 0; k < numKeys; ++k)
            g.drawText (keyNames[k], juce::Rectangle<float> ((float) (cellX0 + cellPitchX * k), 32.0f, (float) cellW, 12.0f),
                        juce::Justification::centred, false);

        const int currentKey = finder.keyIndex(), currentRow = finder.scaleIndex() - 1;
        for (int row = 0; row < numRows; ++row)
        {
            bool any = false;
            for (int k = 0; k < numKeys; ++k)
                any = any || fits[cellBit (row, k)];
            g.setFont (neon::font (12.0f));
            g.setColour (any ? phosphor : phosphorDim.withAlpha (0.6f));
            g.drawText (Harmony::scaleName ((Scale) (row + 1)), juce::Rectangle<float> (8.0f, (float) (48 + cellPitchY * row), 120.0f, 17.0f),
                        juce::Justification::centredLeft, false);

            for (int k = 0; k < numKeys; ++k)
            {
                const auto cell = cellArea (k, row).toFloat();
                if (fits[cellBit (row, k)])
                {
                    const bool hover = k == hoverKey && row == hoverRow;
                    g.setColour (hover ? phosphor.withAlpha (0.9f) : neon::amber.withAlpha (0.18f));
                    g.fillRect (cell);
                    g.setColour (neon::amber.withAlpha (0.5f));
                    g.drawRect (cell, 1.0f);
                    if (hover)
                    {
                        g.setColour (screenEdge);
                        g.setFont (neon::font (11.0f, true));
                        g.drawText (keyNames[k], cell, juce::Justification::centred, false);
                    }
                    else
                        drawGlowText (g, keyNames[k], cell, neon::phosphorOf (neon::amber), neon::font (11.0f, true), juce::Justification::centred, 0.3f);
                }
                else
                {
                    g.setColour (phosphorDim.withAlpha (0.45f));
                    g.setFont (neon::font (11.0f));
                    g.drawText (juce::String (juce::CharPointer_UTF8 ("\xc2\xb7")), cell, juce::Justification::centred, false);
                }
                if (k == currentKey && row == currentRow)
                {
                    g.setColour (phosphor.withAlpha (0.9f));
                    g.drawRect (cell.expanded (1.0f), 1.0f);
                }
            }
        }

        // Footer: what a click does.
        juce::String footer = "Click a lit key: KEY and SCALE change, the steps refill; UNDO restores.  Esc closes";
        auto footerColour = phosphorDim;
        if (hoverKey >= 0)
        {
            const auto scale = (Scale) (hoverRow + 1);
            juce::StringArray members;
            for (int s = 0; s < 12; ++s)
                if ((StepSequencer::scaleMask (scale) >> s) & 1)
                    members.add (Harmony::spell (hoverKey + s, hoverKey, scale));
            footer = Harmony::keyName (hoverKey, scale) + ": " + members.joinIntoString (" ") + ".  Click: KEY and SCALE set, steps refilled (UNDO restores)";
            footerColour = phosphor;
        }
        else if (finder.pitchClasses != 0 && count == 0)
            footer = "Let go of a note, or play fewer: no scale on the SCALE list has all of these";
        g.setColour (footerColour);
        g.setFont (neon::font (11.0f));
        g.drawFittedText (footer, juce::Rectangle<int> (8, 256, 452, 16), juce::Justification::centredLeft, 1, 0.7f);
    }

    void mouseMove (const juce::MouseEvent& e) override   { setHover (e.getPosition()); }
    void mouseExit (const juce::MouseEvent&) override      { setHover ({ -1, -1 }); }

    void mouseUp (const juce::MouseEvent& e) override
    {
        int key = -1, row = -1;
        if (! cellAt (e.getPosition(), key, row) || ! scalesWith (finder.pitchClasses)[cellBit (row, key)])
            return;   // unlit cells take no click
        finder.pick (key, (Scale) (row + 1));
        triggerMenuItem();   // closes the map
    }

private:
    ScaleFinder& finder;
    int hoverKey = -1, hoverRow = -1;
    int lastPitchClasses = -1;

    static juce::Rectangle<int> cellArea (int key, int row)
    {
        return { cellX0 + cellPitchX * key, cellY0 + cellPitchY * row, cellW, cellH };
    }

    static bool cellAt (juce::Point<int> p, int& key, int& row)
    {
        for (row = 0; row < numRows; ++row)
            for (key = 0; key < numKeys; ++key)
                if (cellArea (key, row).contains (p))
                    return true;
        return false;
    }

    void setHover (juce::Point<int> p)
    {
        int key = -1, row = -1;
        if (! cellAt (p, key, row) || ! scalesWith (finder.pitchClasses)[cellBit (row, key)])
            key = row = -1;
        if (key != hoverKey || row != hoverRow)
        {
            hoverKey = key;
            hoverRow = row;
            repaint();
        }
    }

    void timerCallback() override
    {
        finder.followHeldKeys();
        if (std::exchange (lastPitchClasses, finder.pitchClasses) != finder.pitchClasses)
            repaint();
    }
};

//==============================================================================
ScaleFinder::ScaleFinder (NeonSynthProcessor& p) : juce::TextButton ("FIND"), synthProcessor (p)
{
    setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
    setColour (juce::TextButton::buttonOnColourId, neon::amber.withAlpha (0.16f));
    setColour (juce::TextButton::textColourOffId,  neon::amber.withAlpha (0.8f));
    setColour (juce::TextButton::textColourOnId,   neon::amber);
    setColour (juce::ComboBox::outlineColourId,    neon::amber.withAlpha (0.6f));
    setTooltip ("FIND: hold notes, then press: every scale that has them all");
    setComponentID ("scaleFind");
    onClick = [this] { showMap(); };
}

std::bitset<144> ScaleFinder::scalesWith (int pcs) noexcept
{
    std::bitset<144> out;
    if (pcs == 0)
        return out;
    for (int row = 0; row < numRows; ++row)
    {
        const int mask = StepSequencer::scaleMask ((Scale) (row + 1));
        for (int key = 0; key < numKeys; ++key)
        {
            // The scale on `key` as pitch-class bits: the mask rotated up by the key.
            const int onKey = ((mask << key) | (mask >> (12 - key))) & 0xfff;
            if ((pcs & ~onKey) == 0)
                out.set (cellBit (row, key));
        }
    }
    return out;
}

int ScaleFinder::keyIndex() const
{
    auto* key = dynamic_cast<juce::AudioParameterChoice*> (synthProcessor.getAPVTS().getParameter ("seqKey"));
    return key != nullptr ? key->getIndex() : 0;
}

int ScaleFinder::scaleIndex() const
{
    auto* scale = dynamic_cast<juce::AudioParameterChoice*> (synthProcessor.getAPVTS().getParameter ("seqScale"));
    return scale != nullptr ? scale->getIndex() : 0;
}

void ScaleFinder::followHeldKeys()
{
    std::array<int, 16> held {};
    const int count = synthProcessor.getHeldKeys (held);
    if (count == 0)
        return;   // let go: the last set stays, so you can play, release, then pick

    int pcs = 0;
    juce::StringArray names;
    for (int i = 0; i < count; ++i)
    {
        pcs |= 1 << (held[(size_t) i] % 12);
        names.add (juce::MidiMessage::getMidiNoteName (held[(size_t) i], true, true, 4));   // sharps, as KEY's menu
    }
    pitchClasses = pcs;
    heldText = names.joinIntoString (" ");
}

void ScaleFinder::pick (int key, StepSequencer::Scale scale)
{
    auto& apvts = synthProcessor.getAPVTS();
    const std::pair<const char*, int> picks[] = { { "seqKey", key }, { "seqScale", (int) scale } };
    for (const auto& [id, index] : picks)
    {
        if (auto* parameter = apvts.getParameter (id))
        {
            parameter->beginChangeGesture();
            parameter->setValueNotifyingHost (parameter->convertTo0to1 ((float) index));
            parameter->endChangeGesture();
        }
    }
    if (onPick != nullptr)
        onPick();
}

void ScaleFinder::showMap()
{
    followHeldKeys();
    juce::PopupMenu menu;
    menu.setLookAndFeel (&getLookAndFeel());
    menu.addCustomItem (1, std::make_unique<Map> (*this), nullptr, "FIND: the scales that have the notes held");
    setToggleState (true, juce::dontSendNotification);
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withPreferredPopupDirection (juce::PopupMenu::Options::PopupDirection::upwards),
                        [safe = juce::Component::SafePointer<ScaleFinder> (this)] (int)
                        {
                            if (safe != nullptr)
                                safe->setToggleState (false, juce::dontSendNotification);
                        });
}
