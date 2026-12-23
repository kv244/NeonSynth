// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

// The editor's layout and painting: the window's scale, the knob rows, layout(), paintContent()
// and the control set-up helpers, moved here unchanged from NeonSynthEditor.cpp in v1.17.1.

#include "plugin/NeonSynthProcessor.h"
#include "gui/NeonSynthEditor.h"
#include "gui/UpdateNotice.h"
#include "gui/RecordControls.h"

namespace
{
    // The window opens at this scale on a screen too small for it at 100%.
    constexpr float smallScreenScale = 0.75f;
}

void NeonSynthEditor::resized()
{
    // Everything is laid out in design units inside "content"; the window just scales it.
    content.setBounds (0, 0, baseWidth, baseHeight);
    content.setTransform (juce::AffineTransform::scale (scale()));
}

void NeonSynthEditor::paint (juce::Graphics& g)
{
    g.fillAll (neon::crt::casing);   // the strip around the content when the window is a pixel off the aspect ratio: the casing
}

float NeonSynthEditor::openingScale()
{
    constexpr int titleBar = 48;
    if (const auto* display = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
    {
        const auto area = display->userBounds;   // logical pixels, bars excluded
        if (area.getWidth() < baseWidth || area.getHeight() < baseHeight + titleBar)
            return smallScreenScale;
    }
    return 1.0f;
}

std::vector<NeonSynthEditor::KnobSlot> NeonSynthEditor::knobRowFor (StripMode mode)
{
    if (mode == StripMode::shape)
        return { { &chopOvertoneKnob, &chopOvertoneReadout, "OVERTONE" }, { &chopCombKnob, &chopCombReadout, "COMB" },
                 { &noiseKnob, &noiseReadout, "NOISE" }, { &foldDriveKnob, &foldDriveReadout, "DRIVE" },
                 { &foldMixKnob, &foldMixReadout, "FOLD" }, { &foldVelKnob, &foldVelReadout, "VEL" } };

    if (mode == StripMode::granular)
        return { { &smpRootKnob, &smpRootReadout, "ROOT" }, { &grPosKnob, &grPosReadout, "POS" },
                 { &grScanKnob, &grScanReadout, "SCAN" }, { &grSizeKnob, &grSizeReadout, "SIZE" },
                 { &grDensityKnob, &grDensityReadout, "DENS" }, { &grSprayKnob, &grSprayReadout, "SPRAY" },
                 { &grJitterKnob, &grJitterReadout, "JITTER" } };

    return { { &smpRootKnob, &smpRootReadout, "ROOT" }, { &smpStartKnob, &smpStartReadout, "START" },
             { &smpLoopStartKnob, &smpLoopStartReadout, "L.START" }, { &smpLoopEndKnob, &smpLoopEndReadout, "L.END" },
             { &smpXfadeKnob, &smpXfadeReadout, "XFADE" } };
}

std::vector<NeonSynthEditor::KnobSlot> NeonSynthEditor::ringRow()
{
    return { { &ringRatioKnob, &ringRatioReadout, "RATIO" }, { &ringHzKnob, &ringHzReadout, "HZ" },
             { &ringTrackButton, &ringTrackReadout, "TRACK" }, { &ringMixKnob, &ringMixReadout, "MIX" },
             { &fmIndexKnob, &fmIndexReadout, "INDEX" }, { &fmVelKnob, &fmVelReadout, "VEL" } };
}

std::vector<NeonSynthEditor::KnobSlot> NeonSynthEditor::allKnobSlots()
{
    std::vector<KnobSlot> all;
    for (const auto mode : { StripMode::sample, StripMode::granular, StripMode::shape })
    {
        const auto row = knobRowFor (mode);
        all.insert (all.end(), row.begin(), row.end());
    }
    const auto ring = ringRow();
    all.insert (all.end(), ring.begin(), ring.end());
    return all;
}

juce::Range<int> NeonSynthEditor::rowKnobSpan (int i, int count) noexcept
{
    const auto edge = [count] (int k) { return 32 + juce::roundToInt (368.0f * (float) k / (float) count); };
    return { edge (i), edge (i + 1) };
}

void NeonSynthEditor::layoutKnobRow()
{
    for (const auto& slot : allKnobSlots())
    {
        slot.knob->setVisible (false);
        slot.readout->setVisible (false);
    }
    const auto row = knobRow();
    for (size_t i = 0; i < row.size(); ++i)
    {
        const auto span = rowKnobSpan ((int) i, (int) row.size());
        if (row[i].knob == &ringTrackButton)   // a lit switch where a knob would be, level with the knobs' middle
            row[i].knob->setBounds (juce::Rectangle<int> (juce::jmin (64, span.getLength() - 6), 22).withCentre ({ span.getStart() + span.getLength() / 2, 541 }));
        else
            row[i].knob->setBounds (span.getStart(), 516, span.getLength(), 52);
        row[i].readout->setBounds (span.getStart(), 588, span.getLength(), 14);
        row[i].knob->setVisible (true);
        row[i].readout->setVisible (true);
    }
}

void NeonSynthEditor::layout()
{
    // Header
    // The page tabs after HOLD; the preset box narrower (130 of 166) and everything moved left:
    // [<] box [>] [SAVE] [A] [B] [A>B] [HOLD] [PLAY] [FEEDBACK] [FX] [GRAIN] "16 V" and the lights, then [?].
    // v1.16.5: the GRAIN tab's 62 units come from the preset bar (30: SAVE 50, the name 120) and the lights (32).
    // v1.18.2: A/B compare right of SAVE, [A] [B] [A>B]; HOLD after it, ending where SCANLINES did;
    // SCANLINES moved to the view's tab row.
    presetBar.setBounds (228, 26, 242, 32);
    abCompare.setBounds (474, 26, 90, 32);
    holdButton.setBounds (568, 26, 46, 32);
    pageBar.setBounds (618, 26, pageBar.getTotalWidth(), 32);   // PLAY 50, FEEDBACK 78, FX 42, GRAIN 58: 618 to 858
    voiceCountReadout.setBounds (860, 33, 30, 18);   // "16 V" or "MONO"
    voiceLeds.setBounds (892, 31, 336, 22);          // 21 px a light, room for "C#4"
    helpButton.setBounds (1230, 26, 34, 32);

    // SOURCE panel (16, 82, 400 x 548)
    sourceCombo.setBounds (32, 118, 176, 32);
    waveformCombo.setBounds (216, 118, 184, 32);
    loadButton.setBounds (32, 160, 64, 28);
    padButton.setBounds (102, 160, 56, 28);
    smpLoopCombo.setBounds (166, 160, 234, 28);
    sampleNameLabel.setBounds (32, 194, 258, 18);
    sampleStatusLabel.setBounds (294, 194, 106, 18);
    sampleView.setBounds (32, 218, 368, 290);
    shapeView.setBounds (32, 218, 368, 290);
    customButton.setBounds (32, 192, 84, 22);   // in the sample name's row, which the shape strip doesn't use
    naiveButton.setBounds (122, 192, 76, 22);
    drawButton.setBounds (204, 192, 68, 22);
    sourceTabButton.setBounds (284, 89, 64, 22);   // in the title row, as AMP / FILTER sit in the envelope's
    ringTabButton.setBounds (348, 89, 52, 22);
    layoutKnobRow();

    // Middle: view (428, 82, 524 x 262); under it (and under OUTPUT) the page (Page::area)
    scopeButton.setBounds (444, 92, 92, 28);
    spectrumButton.setBounds (536, 92, 110, 28);
    harmonicsButton.setBounds (646, 92, 120, 28);
    scanlinesButton.setBounds (776, 92, 88, 28);   // v1.18.2: between HARMONICS and [CODE]
    codeButton.setBounds (868, 92, 68, 28);   // v1.18.0: the free end of the view's tab row
    oscilloscope.setBounds (444, 128, 492, 204);
    spectrum.setBounds (444, 128, 492, 204);
    harmonicsView.setBounds (444, 128, 492, 204);
    if (updateNotice != nullptr)
        updateNotice->setBounds (452, 136, 476, 30);   // v1.18.2: over the top of the scope's trace area
    if (recordControls != nullptr)   // v1.18.2: the strip over the logo; the Save dialog over the whole window
    {
        recordControls->strip.setBounds (RecordStrip::designX, RecordStrip::designY, RecordStrip::width, RecordStrip::height);
        recordControls->dialog.setBounds (0, 0, baseWidth, baseHeight);
    }

    // OUTPUT panel (the top of the right-hand column): WIDTH across the top, CHARACTER and its
    // MIX under it, then a channel strip: the GAIN fader (dB marks to its left,
    // readout under it) beside the L / R meter, shortened in v1.13.0 to make room.
    widthSlider.setBounds (1030, 126, 150, 28);
    widthReadout.setBounds (1184, 132, 64, 16);
    characterCombo.setBounds (1078, 160, 170, 24);
    characterMixSlider.setBounds (1030, 192, 150, 28);
    characterMixReadout.setBounds (1184, 198, 64, 16);
    gainSlider.setBounds (1014, outputStripTop + 16, 36, 80);
    gainReadout.setBounds (976, outputStripTop + 98, 82, 14);
    meter.setBounds (1072, outputStripTop + 12, 176, outputPanel.getBottom() - 8 - (outputStripTop + 12));

    // SEQUENCER panel (16, 642, 1248 x 204)
    seqOnButton.setBounds (150, 652, 72, 28);
    seqSyncButton.setBounds (228, 652, 72, 28);
    seqRateCombo.setBounds (308, 652, 80, 28);
    seqModeCombo.setBounds (396, 652, 124, 28);
    seqTempoSlider.setBounds (602, 652, 116, 28);
    seqTempoReadout.setBounds (722, 656, 92, 20);
    seqSwingSlider.setBounds (884, 652, 100, 28);
    seqSwingReadout.setBounds (988, 656, 48, 20);
    seqGateSlider.setBounds (1100, 652, 92, 28);
    seqGateReadout.setBounds (1196, 656, 52, 20);
    // The pattern row, then the grid, 30 px shorter than before.
    patternRow.setBounds (150, 690, 604, 24);   // LENGTH 150, KEY 262, SCALE 326, TOOLS 502, ENTER 594, UNDO 682
    stepGrid.setBounds (32, 722, 1216, 112);
    scaleFinder.setBounds (762, 690, 64, 24);   // v1.18.2: FIND, the free gap right of UNDO
    chordBox.setBounds (1092, 690, 100, 24);
    chordStepsButton.setBounds (1196, 690, 52, 24);
    arpControls.layout();   // v1.18.3: ARP and ARP OCT, the gap between FIND and CHORD
    chordReadout.setBounds (828, 58, 420, 13);   // under the lights, above the header's rule

    if (auto& page = pages[(size_t) shownPage]; page != nullptr)
        page->layoutPage();   // only the page shown (a page is laid out when it is shown)

    scanlines.setBounds (0, 0, baseWidth, baseHeight);
    midiLearnOverlay.setBounds (0, 0, baseWidth, baseHeight);
    backdrop.invalidate();   // the fader's dB marks follow the fader

    // Every readout is 12 px or more at 100%.
    for (auto* label : { &gainReadout, &widthReadout, &characterMixReadout, &voiceCountReadout,
                         &seqTempoReadout, &seqSwingReadout, &seqGateReadout, &sampleNameLabel, &sampleStatusLabel,
                         &smpRootReadout, &smpStartReadout, &smpLoopStartReadout, &smpLoopEndReadout, &smpXfadeReadout,
                         &grPosReadout, &grScanReadout, &grSizeReadout, &grDensityReadout, &grSprayReadout, &grJitterReadout,
                         &chopOvertoneReadout, &chopCombReadout, &noiseReadout, &foldDriveReadout, &foldMixReadout, &foldVelReadout,
                         &ringRatioReadout, &ringHzReadout, &ringTrackReadout, &ringMixReadout, &fmIndexReadout, &fmVelReadout })
        label->setFont (neon::font (12.0f));
    voiceCountReadout.setFont (neon::font (12.0f, true));   // it names the lights, as the panel labels do
}

void NeonSynthEditor::paintContent (juce::Graphics& g)
{
    namespace frame = neon::crt::frame;
    const auto window = juce::Rectangle<int> (0, 0, baseWidth, baseHeight).toFloat();
    frame::drawBackdrop (g, window);

    {
        // The panels' outer glow stops at the glass, as light inside a tube would.
        juce::Graphics::ScopedSaveState state (g);
        g.reduceClipRegion (frame::glassShape (window));
        struct Panel { juce::Rectangle<int> area; juce::Colour colour; int header; };
        for (const auto& p : { Panel { { 16, 82, 400, 548 },   neon::cyan,    30 },   // source
                               Panel { { 428, 82, 524, 262 },  neon::cyan,    42 },   // view
                               Panel { outputPanel,            neon::cyan,    30 },   // output
                               Panel { { 16, 642, 1248, 204 }, neon::amber,   46 } }) // sequencer: its control row
            frame::drawSection (g, p.area.toFloat(), p.colour, (float) p.header);
        pages[(size_t) shownPage]->paintPanels (g);   // the middle row's panels
        frame::drawHeaderRule (g, { 16.0f, 14.0f, 1248.0f, 56.0f });   // the header band (16, 14, 1248 x 56) has no box
    }

    // Header
    frame::drawName (g, { 30.0f, 20.0f, 190.0f, 44.0f }, NEONSYNTH_VERSION_STRING);

    const auto title = [&g] (const char* text, juce::Colour colour, int x, int y, int w = 150)
    {
        frame::drawTitle (g, text, juce::Rectangle<int> (x, y, w, 18).toFloat(), colour);
    };
    const auto label = [&g] (const char* text, juce::Colour colour, int x, int y, int w, int h, juce::Justification j = juce::Justification::left)
    {
        frame::drawLabel (g, text, juce::Rectangle<int> (x, y, w, h).toFloat(), colour, j);
    };

    // SOURCE: the title, what the strip below shows, and the names of the knobs under it
    // (the SHAPE / RING tabs took the title row's hint; the first tab names the strip.)
    title ("SOURCE", neon::cyan, 32, 92, 118);
    const auto row = knobRow();
    for (size_t i = 0; i < row.size(); ++i)
    {
        const auto span = rowKnobSpan ((int) i, (int) row.size());
        const auto colour = row[i].knob == &smpRootKnob || stripMode != StripMode::granular ? neon::cyan : neon::magenta;
        const float alpha = row[i].knob->getAlpha();   // RING: a dimmed control's name dims with it
        if (alpha < 1.0f)
            g.beginTransparencyLayer (alpha);   // (a label's lit colour is mixed with white, so its own alpha would barely show)
        label (row[i].name, colour, span.getStart(), 572, span.getLength(), 14, juce::Justification::centred);
        if (alpha < 1.0f)
            g.endTransparencyLayer();
    }

    // Output
    title ("OUTPUT", neon::cyan, 980, 92, 268);
    label ("WIDTH", neon::cyan, 980, 132, 48, 16);
    label ("CHARACTER", neon::cyan, 980, 164, 94, 16);
    label ("MIX",   neon::cyan, 980, 198, 48, 16);
    label ("GAIN",  neon::cyan, 976, outputStripTop, 82, 14, juce::Justification::centred);

    // The fader's groove and its dB marks, at the fader's own positions for those values.
    frame::drawFaderGroove (g, gainSlider.getBounds().toFloat().expanded (4.0f, 2.0f));
    for (const float db : { 6.0f, 0.0f, -12.0f, -24.0f, -48.0f })
    {
        const float y = (float) gainSlider.getY() + gainSlider.getPositionOfValue (db);
        // +6 is a tick only: its number would crowd the 0 just below it
        const auto numberArea = db > 0.0f ? juce::Rectangle<float>() : juce::Rectangle<float> (972.0f, std::round (y) - 7.0f, 28.0f, 14.0f);
        frame::drawDbMark (g, y, 1010.0f, juce::approximatelyEqual (db, 0.0f), numberArea, juce::String (juce::roundToInt (db)));
    }

    // Sequencer
    title ("SEQUENCER", neon::amber, 32, 657, 114);
    label ("TEMPO", neon::amber, 544, 656, 56, 20);
    label ("SWING", neon::amber, 830, 656, 52, 20);
    label ("GATE",  neon::amber, 1056, 656, 42, 20);
    label ("ARP",   neon::amber, 832, 692, 24, 20);
    label ("CHORD", neon::amber, 1036, 692, 52, 20);

    pages[(size_t) shownPage]->paintLabels (g);
}

juce::String NeonSynthEditor::fitSampleName (const juce::String& name, const juce::String& details) const
{
    const auto font = sampleNameLabel.getFont();
    const auto width = [&font] (const juce::String& text)
    {
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (font, text, 0.0f, 0.0f);
        return glyphs.getBoundingBox (0, -1, true).getWidth();
    };

    const float available = (float) sampleNameLabel.getWidth() - 4.0f;
    if (width (name + details) <= available)
        return name + details;

    auto shortened = name;
    while (shortened.length() > 1 && width (shortened + "..." + details) > available)
        shortened = shortened.dropLastCharacters (1);
    return shortened.trimEnd() + "..." + details;
}

juce::String NeonSynthEditor::formatSampleRate (double rate)
{
    if (rate <= 0.0)
        return {};
    const auto hz = juce::roundToInt (rate);
    const int decimals = hz % 1000 == 0 ? 0 : (hz % 100 == 0 ? 1 : 2);
    return juce::String (hz / 1000.0, decimals) + " kHz";
}

void NeonSynthEditor::setUpLinearSlider (juce::Slider& slider, juce::Colour colour)
{
    slider.setSliderStyle (juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setColour (juce::Slider::thumbColourId,      colour);
    slider.setColour (juce::Slider::trackColourId,      colour.withAlpha (0.3f));
    slider.setColour (juce::Slider::backgroundColourId, juce::Colours::black);
    content.addAndMakeVisible (slider);
}

void NeonSynthEditor::setUpReadout (juce::Label& label, juce::Colour colour, juce::Justification justification)
{
    label.setColour (juce::Label::textColourId, colour);
    label.setJustificationType (justification);
    label.setInterceptsMouseClicks (false, false);
    label.setBorderSize ({});
    content.addAndMakeVisible (label);
}
