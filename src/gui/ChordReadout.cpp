// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

// The header's chord / MIDI learn line (v1.16.2): see ChordReadout.h.

#include "gui/ChordReadout.h"
#include "gui/CrtFrame.h"
#include "plugin/Chord.h"

ChordReadout::ChordReadout (NeonSynthProcessor& p, const VoiceLeds& lights)
    : synthProcessor (p), voiceLights (lights)
{
    setInterceptsMouseClicks (false, false);
    setPaintingIsUnclipped (true);   // ARP's pill is half a unit taller than the line at either edge
    setComponentID ("chordReadout");
    auto& apvts = p.getAPVTS();
    keyParameter    = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("seqKey"));
    scaleParameter  = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("seqScale"));
    voiceCountValue = apvts.getRawParameterValue ("voiceCount");
    chordParameter   = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("chord"));
    modeParameter    = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("seqMode"));
    chordStepsValue  = apvts.getRawParameterValue ("chordSteps");
    sequencerOnValue = apvts.getRawParameterValue ("seqOn");
    arpOctavesParameter = dynamic_cast<juce::AudioParameterInt*> (apvts.getParameter ("arpOct"));
}

std::unique_ptr<juce::AccessibilityHandler> ChordReadout::createAccessibilityHandler()
{
    struct Handler : juce::AccessibilityHandler
    {
        explicit Handler (ChordReadout& r) : juce::AccessibilityHandler (r, juce::AccessibilityRole::staticText), readout (r) {}
        juce::String getTitle() const override   { return readout.getText(); }
        ChordReadout& readout;
    };
    return std::make_unique<Handler> (*this);
}

bool ChordReadout::lightsGlow() const
{
    for (int i = 0; i < NeonSynthProcessor::numVoices; ++i)
        if (voiceLights.getShownNote (i) >= 0)
            return true;
    return false;
}

void ChordReadout::repaintLine()
{
    if (auto* parent = getParentComponent())
        parent->repaint (getBounds().expanded (1));   // the pill's edges with it
}

HarmonyText::Line ChordReadout::arpLine (const HarmonyText::Inputs& in)
{
    HarmonyText::ArpInputs now;
    now.arp = synthProcessor.getArpShown();
    if (now.arp.count > 0)
    {
        now.chord = in.chord;
        now.octaves = arpOctavesParameter != nullptr ? arpOctavesParameter->get() : 1;
        now.key = in.key;
        now.scale = in.scale;
        lastArp = now;
    }
    else if (lastArp.arp.count > 0 && lightsGlow())
        lastArp.arp.playingSlot = lastArp.arp.playingNote = -1;   // let go: the notes stay while they fade, none lit
    else
        lastArp = {};
    return HarmonyText::buildArp (lastArp, (float) getWidth());
}

juce::String ChordReadout::hintText() const
{
    if (synthProcessor.isArpOn())
        return chordParameter != nullptr && chordParameter->getIndex() > 0
                 ? "ARP: hold a key for its chord. The pattern gives the rhythm"
                 : "ARP: hold keys for the pitches. The pattern gives the rhythm";
    if (chordParameter == nullptr || modeParameter == nullptr || chordStepsValue == nullptr || sequencerOnValue == nullptr
        || chordParameter->getIndex() == 0 || chordStepsValue->load() > 0.5f || sequencerOnValue->load() < 0.5f)
        return {};
    if (modeParameter->getIndex() == 0)   // Layer: the keys play chords, the pattern single notes
        return "CHORD: keys only. Light STEPS for chords on the pattern";
    return "CHORD: " + modeParameter->getCurrentChoiceName() + " takes the keys. Light STEPS for chords on the pattern";
}

void ChordReadout::refresh (const juce::String& learnStatus)
{
    HarmonyText::Inputs in;
    in.chord = synthProcessor.getChordShown();
    in.chordSetting = chordParameter != nullptr ? (Chord::Type) chordParameter->getIndex() : Chord::Type::off;
    in.numHeld = synthProcessor.getHeldKeys (in.held);
    in.key = keyParameter != nullptr ? keyParameter->getIndex() : 0;
    in.scale = scaleParameter != nullptr ? (StepSequencer::Scale) scaleParameter->getIndex() : StepSequencer::Scale::off;
    in.voiceLimit = voiceCountValue != nullptr ? juce::roundToInt (voiceCountValue->load()) : NeonSynthProcessor::numVoices;

    const bool wasArpLine = lastArp.arp.count > 0;
    const bool arpOn = synthProcessor.isArpOn();
    HarmonyText::Line freshLine;
    if (arpOn && ! in.chord.silent)
        freshLine = arpLine (in);
    else
    {
        lastArp = {};
        freshLine = HarmonyText::build (in);
    }

    if (freshLine.empty() && ! in.chord.silent && ! arpOn && ! wasArpLine)
    {
        // Let go: keep the last line while any light still glows (the lights' afterglow). A
        // silenced chord has no lights, so its line goes with the key.
        if (lightsGlow() && ! (line.size() > 0 && line.front().colour == neon::amber))
            freshLine = line;
    }

    const auto newHint = freshLine.empty() ? hintText() : juce::String();

    if (freshLine != line || learnStatus != status || newHint != hint)
    {
        hint = newHint;
        line = std::move (freshLine);
        status = learnStatus;
        repaintLine();
    }
}

void ChordReadout::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    const auto regular = neon::font (12.0f);
    if (status.isNotEmpty())
    {
        // A long control name may not fit the 420 units: squeeze the text rather than cut it.
        auto font = regular;
        const float width = juce::GlyphArrangement::getStringWidth (font, status);
        if (width > area.getWidth())
            font = font.withHorizontalScale (juce::jmax (0.6f, area.getWidth() / width));
        neon::crt::drawGlowText (g, status, area, neon::crt::phosphor, font, juce::Justification::centredLeft, 0.35f);
        return;
    }
    if (line.empty())
    {
        if (hint.isNotEmpty())
            neon::crt::drawGlowText (g, hint, area, neon::crt::phosphor.withAlpha (0.55f), regular, juce::Justification::centredLeft, 0.15f);
        return;
    }

    const auto bold = neon::font (12.0f, true);
    float width = HarmonyText::widthOf (line);

    // Too wide for the 420 units: the context goes first, then the text squeezes; never cut.
    auto shown = line;
    if (width > area.getWidth())
    {
        while (shown.size() > 1 && shown.back().text.startsWith ("   "))
        {
            width -= juce::GlyphArrangement::getStringWidth (shown.back().bold ? bold : regular, shown.back().text);
            shown.pop_back();
        }
    }
    const float squeeze = width > area.getWidth() ? juce::jmax (0.6f, area.getWidth() / width) : 1.0f;

    for (const auto& segment : shown)
    {
        const auto font = (segment.bold ? bold : regular).withHorizontalScale (squeeze);
        if (segment.pill)
        {
            const auto word = area.withTrimmedLeft (juce::GlyphArrangement::getStringWidth (font, " "));
            g.setColour (segment.colour);
            g.fillRoundedRectangle (word.withWidth (juce::GlyphArrangement::getStringWidth (font, segment.text.trimStart()))
                                        .expanded (2.0f, 0.5f), 3.0f);
            g.setFont (font);
            g.setColour (neon::background);
            g.drawText (segment.text.trimStart(), word, juce::Justification::centredLeft, false);
        }
        else if (segment.glow > 0.0f)
            neon::crt::drawGlowText (g, segment.text, area, segment.colour, font, juce::Justification::centredLeft, segment.glow);
        else
        {
            g.setFont (font);
            g.setColour (segment.colour);
            g.drawText (segment.text, area, juce::Justification::centredLeft, false);
        }
        area.removeFromLeft (juce::GlyphArrangement::getStringWidth (font, segment.text));
    }
}
