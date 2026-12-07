// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

// The header's chord / MIDI learn line (v1.16.2): see ChordReadout.h.

#include "gui/ChordReadout.h"
#include "gui/CrtFrame.h"
#include "plugin/Chord.h"

namespace
{
    const juce::Colour litPhosphor { 0xff8dffd0 };   // the voice lights' lit colour: the name belongs to them
}

ChordReadout::ChordReadout (NeonSynthProcessor& p, const VoiceLeds& lights)
    : synthProcessor (p), voiceLights (lights)
{
    setInterceptsMouseClicks (false, false);
    setComponentID ("chordReadout");
    auto& apvts = p.getAPVTS();
    keyParameter    = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("seqKey"));
    scaleParameter  = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("seqScale"));
    voiceCountValue = apvts.getRawParameterValue ("voiceCount");
    chordParameter   = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("chord"));
    modeParameter    = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("seqMode"));
    chordStepsValue  = apvts.getRawParameterValue ("chordSteps");
    sequencerOnValue = apvts.getRawParameterValue ("seqOn");
}

juce::String ChordReadout::hintText() const
{
    if (chordParameter == nullptr || modeParameter == nullptr || chordStepsValue == nullptr || sequencerOnValue == nullptr
        || chordParameter->getIndex() == 0 || chordStepsValue->load() > 0.5f || sequencerOnValue->load() < 0.5f)
        return {};
    if (modeParameter->getIndex() == 0)   // Layer: the keys play chords, the pattern single notes
        return "CHORD: keys only. Light STEPS for chords on the pattern";
    return "CHORD: " + modeParameter->getCurrentChoiceName() + " takes the keys. Light STEPS for chords on the pattern";
}

juce::String ChordReadout::chordName (const MidiRouter::ChordShown& chord) const
{
    auto text = Chord::name (chord.type, chord.notes);
    if (chord.type == Chord::Type::diatonic && keyParameter != nullptr && scaleParameter != nullptr)
    {
        // Diatonic's chord depends on KEY and SCALE, so it says which; SCALE Off builds on the major scale.
        const auto scale = scaleParameter->getIndex() == 0 ? juce::String ("Major") : scaleParameter->getCurrentChoiceName();
        text << " (Diatonic, " << keyParameter->getCurrentChoiceName() << " " << scale << ")";
    }
    return text + ":";
}

void ChordReadout::refresh (const juce::String& learnStatus)
{
    juce::String newName, newNotes, newDropped;
    if (const auto chord = synthProcessor.getChordShown(); chord.type != Chord::Type::off && chord.notes.count > 0)
    {
        newName = chordName (chord);
        juce::StringArray sounding, lost;
        for (int i = 0; i < chord.notes.count; ++i)
            (i < chord.played ? sounding : lost).add (VoiceLeds::noteName (chord.notes.note[(size_t) i]));
        newNotes = " " + sounding.joinIntoString (" ");
        if (! lost.isEmpty())
            newDropped = " (" + lost.joinIntoString (" ") + " dropped: VOICES "
                       + juce::String (voiceCountValue != nullptr ? juce::roundToInt (voiceCountValue->load()) : NeonSynthProcessor::numVoices) + ")";
    }
    else
    {
        // Let go: keep the last chord while any light still glows (the lights' afterglow).
        bool glowing = false;
        for (int i = 0; i < NeonSynthProcessor::numVoices && ! glowing; ++i)
            glowing = voiceLights.getShownNote (i) >= 0;
        if (glowing)
        {
            newName = name;
            newNotes = notes;
            newDropped = dropped;
        }
    }

    const auto newHint = newName.isEmpty() ? hintText() : juce::String();

    if (newName != name || newNotes != notes || newDropped != dropped || learnStatus != status || newHint != hint)
    {
        hint = newHint;
        name = newName;
        notes = newNotes;
        dropped = newDropped;
        status = learnStatus;
        repaint();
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
    if (name.isEmpty())
    {
        if (hint.isNotEmpty())
            neon::crt::drawGlowText (g, hint, area, neon::crt::phosphor.withAlpha (0.55f), regular, juce::Justification::centredLeft, 0.15f);
        return;
    }

    const auto bold = neon::font (12.0f, true);
    neon::crt::drawGlowText (g, name, area, litPhosphor, bold, juce::Justification::centredLeft, 0.25f);
    area.removeFromLeft (juce::GlyphArrangement::getStringWidth (bold, name));
    g.setFont (regular);
    g.setColour (neon::crt::phosphor);
    g.drawText (notes, area, juce::Justification::centredLeft, false);
    area.removeFromLeft (juce::GlyphArrangement::getStringWidth (regular, notes));
    g.setColour (neon::amber);
    g.drawText (dropped, area, juce::Justification::centredLeft, false);
}
