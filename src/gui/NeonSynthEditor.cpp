// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

// The editor's code: construction, layout, painting, the timer and the mouse and file
// handling, compiled once here instead of in every file that includes NeonSynthEditor.h. The
// header keeps the class, its members and the one-line helpers.

#include "plugin/NeonSynthProcessor.h"
#include "gui/NeonSynthEditor.h"

namespace
{
    // How a control that does nothing at the moment is drawn: dimmed, still readable.
    constexpr float unusedAlpha   = 0.45f;   // a source's controls while another source plays
    static_assert (PageBar::dimmedAlpha == unusedAlpha, "a dimmed page tab looks like a dimmed control");

    // The window opens at this scale on a screen too small for it at 100%.
    constexpr float smallScreenScale = 0.75f;
}

NeonSynthEditor::NeonSynthEditor (NeonSynthProcessor& p)
    : AudioProcessorEditor (&p), synthProcessor (p), apvts (p.getAPVTS()), harmonicsView (p, p.getAPVTS()),
      sampleView (p, p.getAPVTS()), shapeView (p, p.getAPVTS()), stepGrid (p)
{
    openUrl = [] (const juce::URL& url) { url.launchInDefaultBrowser(); };   // a PDF opens in the PDF viewer
    // Where the installer puts the manual: beside the Standalone (also the folder of this module in a
    // standalone build), and the install folder from the uninstall key (the VST3 sits in Common Files).
    manualFolders.add (juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory());
   #if JUCE_WINDOWS
    if (const auto where = juce::WindowsRegistry::getValue ("HKEY_LOCAL_MACHINE\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\NeonSynth\\InstallLocation");
        where.isNotEmpty())
        manualFolders.add (juce::File (where));
   #endif
    addAndMakeVisible (content);
    setWantsKeyboardFocus (true);   // the step keys; a click anywhere in the window gives it the keyboard
    content.setLookAndFeel (&crtLook);   // every control inherits the CRT look
    content.setOpaque (true);            // the backdrop covers it, so nothing behind it is ever drawn
    content.onPaint = [this] (juce::Graphics& g)
    {
        // The backdrop, panels and labels change only with the page, its tabs and the source,
        // so they are drawn once into an image and copied from it.
        backdrop.paint (g, content.getLocalBounds(), [this] (juce::Graphics& ig) { paintContent (ig); });
    };

    cutoffValue  = apvts.getRawParameterValue ("cutoff");
    filterValue  = apvts.getRawParameterValue ("filterEnabled");
    gainValue    = apvts.getRawParameterValue ("gain");
    widthValue   = apvts.getRawParameterValue ("width");
    characterMixValue = apvts.getRawParameterValue ("characterMix");
    seqTempoValue = apvts.getRawParameterValue ("seqTempo");
    seqSwingValue = apvts.getRawParameterValue ("seqSwing");
    seqGateValue  = apvts.getRawParameterValue ("seqGate");
    smpRootValue     = apvts.getRawParameterValue ("smpRoot");
    smpStartValue    = apvts.getRawParameterValue ("smpStart");
    smpLoopStartValue = apvts.getRawParameterValue ("smpLoopStart");
    smpLoopEndValue  = apvts.getRawParameterValue ("smpLoopEnd");
    smpXfadeValue    = apvts.getRawParameterValue ("smpXfade");
    grPosValue       = apvts.getRawParameterValue ("grPos");
    grScanValue      = apvts.getRawParameterValue ("grScan");
    grScanSyncValue  = apvts.getRawParameterValue ("grScanSync");
    grFreezeValue    = apvts.getRawParameterValue ("grFreeze");
    grSizeValue      = apvts.getRawParameterValue ("grSize");
    grDensityValue   = apvts.getRawParameterValue ("grDensity");
    grSprayValue     = apvts.getRawParameterValue ("grSpray");
    grJitterValue    = apvts.getRawParameterValue ("grJitter");
    chopOvertoneValue = apvts.getRawParameterValue ("chopOvertone");
    chopCombValue     = apvts.getRawParameterValue ("chopComb");
    noiseValue        = apvts.getRawParameterValue ("noiseLevel");
    foldDriveValue    = apvts.getRawParameterValue ("foldDrive");
    foldVelValue      = apvts.getRawParameterValue ("foldVel");
    foldMixValue      = apvts.getRawParameterValue ("foldMix");
    filterResValue    = apvts.getRawParameterValue ("filterRes");
    filterModeValue   = apvts.getRawParameterValue ("filterMode");
    voiceCountValue = apvts.getRawParameterValue ("voiceCount");   // null in a build without it
    naiveValue     = apvts.getRawParameterValue ("naive");       // the SPECTRUM's aliasing marks
    customValue    = apvts.getRawParameterValue ("custom");
    harmonicsValue = apvts.getRawParameterValue ("harmonics");
    waveformValue  = apvts.getRawParameterValue ("waveform");
    sourceValue    = apvts.getRawParameterValue ("source");
    ringRatioValue = apvts.getRawParameterValue ("ringRatio");
    ringHzValue    = apvts.getRawParameterValue ("ringHz");
    ringTrackValue = apvts.getRawParameterValue ("ringTrack");
    ringMixValue   = apvts.getRawParameterValue ("ringMix");
    fmIndexValue   = apvts.getRawParameterValue ("fmIndex");
    fmVelValue     = apvts.getRawParameterValue ("fmVel");

    // ── Oscillator ───────────────────────────────────────────────────────
    content.addAndMakeVisible (waveformCombo);
    waveformCombo.addItem ("Sine",     1);
    waveformCombo.addItem ("Square",   2);
    waveformCombo.addItem ("Triangle", 3);
    waveformCombo.addItem ("Sawtooth", 4);
    waveformCombo.setColour (juce::ComboBox::outlineColourId, neon::cyan);
    waveformCombo.setColour (juce::ComboBox::textColourId,    neon::cyan);
    waveformCombo.setColour (juce::ComboBox::arrowColourId,   neon::cyan);
    waveformAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
        (apvts, "waveform", waveformCombo);

    content.addAndMakeVisible (sourceCombo);
    sourceCombo.addItemList ({ "Oscillator", "Sample", "Granular", "Random" }, 1);   // same order as the parameter
    sourceCombo.setTooltip ("What the voices play: the oscillator (Waveform), the loaded sample, grains of it, or Random: a pitched wave of 16 random steps that keeps evolving");
    for (auto id : { juce::ComboBox::outlineColourId, juce::ComboBox::textColourId, juce::ComboBox::arrowColourId })
        sourceCombo.setColour (id, neon::cyan);
    sourceAttachment = std::make_unique<ComboBoxAttachment> (apvts, "source", sourceCombo);

    // ── Sample ───────────────────────────────────────────────────────────
    content.addAndMakeVisible (sampleView);
    content.addChildComponent (shapeView);   // in the sample view's place while Oscillator or Random plays
    setUpReadout (sampleNameLabel, neon::cyan, juce::Justification::centredLeft);
    sampleNameLabel.setInterceptsMouseClicks (true, false);   // so its tooltip (the full path) shows
    setUpReadout (sampleStatusLabel, neon::red, juce::Justification::centredRight);

    for (auto* button : { &loadButton, &padButton })
    {
        button->setColour (juce::TextButton::buttonColourId,  juce::Colours::transparentBlack);
        button->setColour (juce::TextButton::textColourOffId, neon::cyan);
        button->setColour (juce::ComboBox::outlineColourId,   neon::cyan.withAlpha (0.6f));
        content.addAndMakeVisible (button);
    }
    loadButton.setTooltip ("Load a WAV, AIFF or FLAC file (or drop one on the synth)");
    padButton.setTooltip ("Go back to the built-in pad");
    loadButton.onClick = [this] { chooseSampleFile(); };
    padButton.onClick  = [this] { synthProcessor.useDefaultSample(); };

    content.addAndMakeVisible (smpLoopCombo);
    smpLoopCombo.addItemList ({ "One-shot", "Loop", "Loop until release" }, 1);   // same order as the parameter
    smpLoopCombo.setTooltip ("One-shot: play to the end.  Loop: loop while the note sounds.  "
                             "Loop until release: loop while the key is held, then play on to the end.");
    for (auto id : { juce::ComboBox::outlineColourId, juce::ComboBox::textColourId, juce::ComboBox::arrowColourId })
        smpLoopCombo.setColour (id, neon::cyan);
    smpLoopAttachment = std::make_unique<ComboBoxAttachment> (apvts, "smpLoop", smpLoopCombo);

    const std::pair<juce::Slider*, const char*> sampleKnobs[] = {
        { &smpRootKnob, "smpRoot" }, { &smpStartKnob, "smpStart" }, { &smpLoopStartKnob, "smpLoopStart" },
        { &smpLoopEndKnob, "smpLoopEnd" }, { &smpXfadeKnob, "smpXfade" } };
    for (size_t i = 0; i < std::size (sampleKnobs); ++i)
    {
        auto* knob = sampleKnobs[i].first;
        knob->setSliderStyle (juce::Slider::Rotary);
        knob->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        knob->setColour (juce::Slider::rotarySliderFillColourId,    neon::cyan);
        knob->setColour (juce::Slider::rotarySliderOutlineColourId, neon::cyan.withAlpha (0.3f));
        knob->setColour (juce::Slider::thumbColourId,               neon::cyan);
        content.addAndMakeVisible (knob);
        sampleKnobAttachments[i] = std::make_unique<SliderAttachment> (apvts, sampleKnobs[i].second, *knob);
    }
    smpRootKnob.setTooltip ("Root: the key at which the sample plays at its own pitch");
    smpXfadeKnob.setTooltip ("Loop crossfade length");
    smpStartKnob.setTooltip ("Start: where in the sample each note begins playing");
    smpLoopStartKnob.setTooltip ("Loop start: where the loop begins (in Loop and Loop until release)");
    smpLoopEndKnob.setTooltip ("Loop end: where the loop jumps back to its start");

    const std::pair<juce::Slider*, const char*> grainKnobs[] = {
        { &grPosKnob, "grPos" }, { &grScanKnob, "grScan" }, { &grSizeKnob, "grSize" },
        { &grDensityKnob, "grDensity" }, { &grSprayKnob, "grSpray" }, { &grJitterKnob, "grJitter" } };
    for (size_t i = 0; i < std::size (grainKnobs); ++i)
    {
        auto* knob = grainKnobs[i].first;
        knob->setSliderStyle (juce::Slider::Rotary);
        knob->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        knob->setColour (juce::Slider::rotarySliderFillColourId,    neon::magenta);
        knob->setColour (juce::Slider::rotarySliderOutlineColourId, neon::magenta.withAlpha (0.3f));
        knob->setColour (juce::Slider::thumbColourId,               neon::magenta);
        content.addChildComponent (knob);
        grainKnobAttachments[i] = std::make_unique<SliderAttachment> (apvts, grainKnobs[i].second, *knob);
    }
    grPosKnob.setTooltip ("Position: where in the sample the cloud sits (or drag the magenta line on the waveform)");
    grScanKnob.setTooltip ("Scan: how fast the cloud moves through the sample, in either direction; 0 freezes it. "
                           "With SCAN SYNC on, its size picks a note length to cross the sample (and its sign the direction)");
    grSizeKnob.setTooltip ("Size: length of each grain");
    grDensityKnob.setTooltip ("Density: grains started per second");
    grSprayKnob.setTooltip ("Spray: how far each grain may start from the cloud's position");
    grJitterKnob.setTooltip ("Pitch jitter: random detune of each grain, in cents");

    // Waveform sculpting: the knob row while Oscillator or Random plays.
    const std::pair<juce::Slider*, const char*> shapeKnobs[] = {
        { &chopOvertoneKnob, "chopOvertone" }, { &chopCombKnob, "chopComb" }, { &noiseKnob, "noiseLevel" },
        { &foldDriveKnob, "foldDrive" }, { &foldMixKnob, "foldMix" }, { &foldVelKnob, "foldVel" } };
    for (size_t i = 0; i < std::size (shapeKnobs); ++i)
    {
        auto* knob = shapeKnobs[i].first;
        knob->setSliderStyle (juce::Slider::Rotary);
        knob->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        knob->setColour (juce::Slider::rotarySliderFillColourId,    neon::cyan);
        knob->setColour (juce::Slider::rotarySliderOutlineColourId, neon::cyan.withAlpha (0.3f));
        knob->setColour (juce::Slider::thumbColourId,               neon::cyan);
        content.addChildComponent (knob);
        shapeKnobAttachments[i] = std::make_unique<SliderAttachment> (apvts, shapeKnobs[i].second, *knob);
    }
    chopOvertoneKnob.setTooltip ("Overtone: how far CHOP cuts the shaded steps. 0% leaves them, 100% silences them, 200% turns them upside down");
    chopCombKnob.setTooltip ("Comb: repeats the 16-step pattern this many times per cycle, for metallic tones");
    noiseKnob.setTooltip ("Noise: crossfades the wave towards white noise, keeping the level steady");
    foldDriveKnob.setTooltip ("Drive: how hard the wavefolder folds the wave back on itself");
    foldMixKnob.setTooltip ("Fold: how much of the folded wave to hear. 0% switches the folder off");
    foldVelKnob.setTooltip ("VEL: how many steps of drive a note's velocity adds at full velocity (harder notes fold more). "
                            "Negative: harder notes fold less. 0 is off");
    foldVelKnob.setDoubleClickReturnValue (true, 0.0);
    for (auto* label : { &chopOvertoneReadout, &chopCombReadout, &noiseReadout, &foldDriveReadout, &foldMixReadout, &foldVelReadout })
        setUpReadout (*label, neon::cyan, juce::Justification::centred);

    for (auto* label : { &smpRootReadout, &smpStartReadout, &smpLoopStartReadout, &smpLoopEndReadout, &smpXfadeReadout,
                         &grPosReadout, &grScanReadout, &grSizeReadout, &grDensityReadout, &grSprayReadout, &grJitterReadout })
        setUpReadout (*label, neon::cyan, juce::Justification::centred);

    // The ring modulator and FM, the knob row's RING tab (every source has it, D3).
    const std::pair<juce::Slider*, const char*> ringKnobs[] = {
        { &ringRatioKnob, "ringRatio" }, { &ringHzKnob, "ringHz" }, { &ringMixKnob, "ringMix" }, { &fmIndexKnob, "fmIndex" },
        { &fmVelKnob, "fmVel" } };
    for (size_t i = 0; i < std::size (ringKnobs); ++i)
    {
        auto* knob = ringKnobs[i].first;
        knob->setSliderStyle (juce::Slider::Rotary);
        knob->setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        knob->setColour (juce::Slider::rotarySliderFillColourId,    neon::cyan);
        knob->setColour (juce::Slider::rotarySliderOutlineColourId, neon::cyan.withAlpha (0.3f));
        knob->setColour (juce::Slider::thumbColourId,               neon::cyan);
        content.addChildComponent (knob);
        ringKnobAttachments[i] = std::make_unique<SliderAttachment> (apvts, ringKnobs[i].second, *knob);
    }
    ringRatioKnob.setTooltip ("Ratio: the carrier's frequency as a multiple of the note's pitch (with TRACK on). "
                              "Whole numbers keep the sound harmonic; values in between, such as 1.41, give bells and clangs");
    ringHzKnob.setTooltip ("Hz: the carrier's own frequency, with TRACK off. Every note is then modulated by the same "
                           "frequency, so the sound turns metallic and out of tune with the keys");
    ringMixKnob.setTooltip ("Mix: how much ring modulation to hear. The sound is multiplied by the carrier, so each of its "
                            "partials splits into two, at the sum and the difference of the frequencies. 0% switches the ring off");
    ringTrackButton.setClickingTogglesState (true);
    ringTrackButton.setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
    ringTrackButton.setColour (juce::TextButton::buttonOnColourId, neon::cyan.withAlpha (0.25f));
    ringTrackButton.setColour (juce::TextButton::textColourOffId,  neon::cyan.withAlpha (0.55f));
    ringTrackButton.setColour (juce::TextButton::textColourOnId,   neon::cyan);
    ringTrackButton.setColour (juce::ComboBox::outlineColourId,    neon::cyan.withAlpha (0.6f));
    ringTrackButton.setTooltip ("Track: the carrier follows each note's pitch (RATIO x the note, through glide, bend and vibrato), "
                                "so the sound keeps its character up and down the keyboard. Off: it stays at HZ");
    content.addChildComponent (ringTrackButton);
    ringTrackAttachment = std::make_unique<ButtonAttachment> (apvts, "ringTrack", ringTrackButton);
    for (auto* label : { &ringRatioReadout, &ringHzReadout, &ringTrackReadout, &ringMixReadout, &fmIndexReadout, &fmVelReadout })
        setUpReadout (*label, neon::cyan, juce::Justification::centred);
    fmVelKnob.setDoubleClickReturnValue (true, 0.0);
    fmVelKnob.setTooltip ("VEL: how many radians of FM INDEX a note's velocity adds at full velocity: harder notes get brighter. "
                          "Negative: harder notes get duller. 0 is off. Works where INDEX does (Oscillator and Random)");

    // SHAPE (named after what the strip shows) / RING: which knob row the panel shows, as AMP / FILTER do for the envelope.
    for (auto* button : { &sourceTabButton, &ringTabButton })
    {
        button->setClickingTogglesState (true);
        button->setRadioGroupId (3);
        button->setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
        button->setColour (juce::TextButton::buttonOnColourId, neon::cyan.withAlpha (0.25f));
        button->setColour (juce::TextButton::textColourOffId,  neon::cyan.withAlpha (0.55f));
        button->setColour (juce::TextButton::textColourOnId,   neon::cyan);
        button->setColour (juce::ComboBox::outlineColourId,    neon::cyan.withAlpha (0.5f));
        content.addAndMakeVisible (button);
    }
    sourceTabButton.setConnectedEdges (juce::Button::ConnectedOnRight);
    ringTabButton.setConnectedEdges (juce::Button::ConnectedOnLeft);
    ringTabButton.setTooltip ("Show the ring modulator and FM: a hidden sine carrier that multiplies the sound (MIX) "
                              "or swings the oscillator's phase (INDEX)");
    sourceTabButton.onClick = [this] { if (sourceTabButton.getToggleState()) setSourceTab (0); };
    ringTabButton.onClick   = [this] { if (ringTabButton.getToggleState())   setSourceTab (1); };
    ringTrackListener = std::make_unique<juce::ParameterAttachment> (*apvts.getParameter ("ringTrack"),
                                                                    [this] (float value)
                                                                    {
                                                                        ringTrackOn = value >= 0.5f;   // (the raw value may not be updated yet)
                                                                        updateRingControls();
                                                                    });
    ringTrackListener->sendInitialUpdate();
    for (auto* label : { &grPosReadout, &grScanReadout, &grSizeReadout, &grDensityReadout, &grSprayReadout, &grJitterReadout })
        label->setColour (juce::Label::textColourId, neon::magenta);

    // Waveform only applies to the oscillator, the loop mode only to Sample, and the strip
    // follows the source: Sample's knobs, Granular's, or (Oscillator and Random) the shape view
    // with the sculpting knobs.
    sourceListener = std::make_unique<juce::ParameterAttachment> (
        *apvts.getParameter ("source"),
        [this] (float value)
        {
            using Source = NeonSynthVoice::Source;
            const auto source = (Source) juce::roundToInt (value);
            const auto mode = source == Source::sample ? StripMode::sample : source == Source::granular ? StripMode::granular : StripMode::shape;
            waveformCombo.setAlpha (source == Source::oscillator ? 1.0f : unusedAlpha);
            smpLoopCombo.setAlpha (mode == StripMode::sample ? 1.0f : unusedAlpha);
            sampleNameLabel.setAlpha (mode == StripMode::shape ? unusedAlpha : 1.0f);
            pageBar.setDimmed (grainPageIndex, source != Source::granular, "the page acts on the Granular source only");
            sampleView.setVisible (mode != StripMode::shape);
            shapeView.setVisible (mode == StripMode::shape);
            // CUSTOM, NAIVE and DRAW take the sample name's row while the strip shows the shape.
            sampleNameLabel.setVisible (mode != StripMode::shape);
            sampleStatusLabel.setVisible (mode != StripMode::shape);
            for (auto* b : { &customButton, &naiveButton, &drawButton })
                b->setVisible (mode == StripMode::shape);
            // The first tab is named after what the strip shows; INDEX dims for Sample and Granular.
            sourceTabButton.setButtonText (mode == StripMode::sample ? "SAMPLE" : mode == StripMode::granular ? "GRAINS" : "SHAPE");
            sourceTabButton.setTooltip (mode == StripMode::sample   ? "Show the sample's knobs (the markers on the waveform can be dragged too)"
                                      : mode == StripMode::granular ? "Show the grain knobs (POS on the waveform can be dragged too)"
                                                                    : "Show the sculpting knobs, CHOP, Noise and Fold (the strip shows one cycle)");
            const bool usable = mode == StripMode::shape;   // Oscillator and Random: FM reaches them
            const bool indexChanges = usable != fmIndexUsable;
            fmIndexUsable = usable;
            updateRingControls();
            if (indexChanges && sourceTab == 1 && getWidth() > 0)
            {
                backdrop.invalidate();   // INDEX's name dims or lights
                content.repaint();
            }
            if (std::exchange (stripMode, mode) != stripMode && getWidth() > 0)
            {
                layoutKnobRow();
                backdrop.invalidate();   // the strip's caption and the knob names change
                content.repaint();
            }
        });
    sourceListener->sendInitialUpdate();

    // ── Voices ───────────────────────────────────────────────────────────
    content.addAndMakeVisible (voiceLeds);
    // Click light N for N voices: one gesture, so a host records it as one edit.
    voiceLeds.onLightClicked = [this] (int count)
    {
        if (auto* param = apvts.getParameter ("voiceCount"))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 ((float) count));
            param->endChangeGesture();
        }
    };
    setUpReadout (voiceCountReadout, neon::cyan, juce::Justification::centredRight);

    // ── Output: display, meter, gain, width ──────────────────────────────
    content.addChildComponent (oscilloscope);
    content.addChildComponent (spectrum);
    content.addChildComponent (harmonicsView);
    content.addAndMakeVisible (meter);

    for (auto* button : { &scopeButton, &spectrumButton, &harmonicsButton })
    {
        button->setClickingTogglesState (true);
        button->setRadioGroupId (1);
        button->setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
        button->setColour (juce::TextButton::buttonOnColourId, neon::cyan.withAlpha (0.25f));
        button->setColour (juce::TextButton::textColourOffId,  neon::cyan.withAlpha (0.55f));
        button->setColour (juce::TextButton::textColourOnId,   neon::cyan);
        button->setColour (juce::ComboBox::outlineColourId,    neon::cyan.withAlpha (0.5f));
        content.addAndMakeVisible (button);
    }
    scopeButton.setConnectedEdges (juce::Button::ConnectedOnRight);
    spectrumButton.setConnectedEdges (juce::Button::ConnectedOnLeft | juce::Button::ConnectedOnRight);
    harmonicsButton.setConnectedEdges (juce::Button::ConnectedOnLeft);
    scopeButton.onClick     = [this] { if (scopeButton.getToggleState())     setView (0); };
    spectrumButton.onClick  = [this] { if (spectrumButton.getToggleState())  setView (1); };
    harmonicsButton.onClick = [this] { if (harmonicsButton.getToggleState()) setView (2); };

    // GAIN: a vertical fader beside the meter, like a mixer's channel strip. The attachment
    // makes a double-click return it to 0 dB; the wheel nudges it.
    setUpLinearSlider (gainSlider, neon::cyan);
    gainSlider.setSliderStyle (juce::Slider::LinearVertical);
    gainSlider.setTooltip ("Output level, in dB. Double-click for 0 dB");
    gainAttachment = std::make_unique<SliderAttachment> (apvts, "gain", gainSlider);
    setUpReadout (gainReadout, neon::cyan, juce::Justification::centred);

    setUpLinearSlider (widthSlider, neon::cyan);
    widthSlider.setTooltip ("Stereo width: how far notes are spread left and right by pitch. 0% is mono");
    widthAttachment = std::make_unique<SliderAttachment> (apvts, "width", widthSlider);
    setUpReadout (widthReadout, neon::cyan, juce::Justification::centredRight);

    // CHARACTER, a menu like the LFO's in OUTPUT's cyan, and its MIX, a bar like WIDTH's.
    for (auto id : { juce::ComboBox::outlineColourId, juce::ComboBox::textColourId, juce::ComboBox::arrowColourId })
        characterCombo.setColour (id, neon::cyan);
    for (const auto* name : VolterraCharacters::names)
        characterCombo.addItem (name, characterCombo.getNumItems() + 1);   // same order as the parameter
    characterCombo.setTooltip ("Character: colours the whole synth's sound, each frequency differently, "
                               "by bending it with a memory of the last moment. MIX sets how much");
    content.addAndMakeVisible (characterCombo);
    characterAttachment = std::make_unique<ComboBoxAttachment> (apvts, "characterType", characterCombo);

    setUpLinearSlider (characterMixSlider, neon::cyan);
    characterMixSlider.setTooltip ("How much of the CHARACTER-coloured sound you hear, from none (0%, "
                                   "switched off, no added delay) to all of it (100%)");
    characterMixAttachment = std::make_unique<SliderAttachment> (apvts, "characterMix", characterMixSlider);
    setUpReadout (characterMixReadout, neon::cyan, juce::Justification::centredRight);

    // ── Step sequencer ───────────────────────────────────────────────────
    // RUN and SYNC are latching buttons (lit = on) rather than tick boxes,
    // so they read as transport controls. ButtonAttachment works with any
    // juce::Button whose clicks toggle its state.
    for (auto* toggle : { &seqOnButton, &seqSyncButton })
    {
        toggle->setClickingTogglesState (true);
        toggle->setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
        toggle->setColour (juce::TextButton::buttonOnColourId, neon::amber.withAlpha (0.30f));
        toggle->setColour (juce::TextButton::textColourOffId,  neon::amber.withAlpha (0.55f));
        toggle->setColour (juce::TextButton::textColourOnId,   neon::amber);
        toggle->setColour (juce::ComboBox::outlineColourId,    neon::amber.withAlpha (0.6f));
        content.addAndMakeVisible (toggle);
    }
    seqOnButton.setTooltip ("Run the step sequencer");
    seqSyncButton.setTooltip ("Follow the host's tempo and transport when it has one; otherwise use TEMPO");
    seqOnAttachment   = std::make_unique<ButtonAttachment> (apvts, "seqOn",   seqOnButton);
    seqSyncAttachment = std::make_unique<ButtonAttachment> (apvts, "seqSync", seqSyncButton);

    setUpLinearSlider (seqTempoSlider, neon::amber);
    seqTempoAttachment = std::make_unique<SliderAttachment> (apvts, "seqTempo", seqTempoSlider);
    setUpReadout (seqTempoReadout, neon::amber, juce::Justification::centredRight);

    for (auto* combo : { &seqRateCombo, &seqModeCombo })
    {
        combo->setColour (juce::ComboBox::outlineColourId, neon::amber);
        combo->setColour (juce::ComboBox::textColourId,    neon::amber);
        combo->setColour (juce::ComboBox::arrowColourId,   neon::amber);
        content.addAndMakeVisible (combo);
    }
    seqRateCombo.addItemList ({ "1/8", "1/16", "1/32", "1/8T", "1/16T" }, 1);   // same order as the parameter
    seqModeCombo.addItemList ({ "Layer", "Replace", "Transpose" }, 1);
    seqRateCombo.setTooltip ("Step length");
    seqModeCombo.setTooltip ("Layer: sequencer + keyboard.  Replace: keyboard ignored.  "
                             "Transpose: the pattern plays while a key is held, shifted by (key - C4).");
    seqRateAttachment = std::make_unique<ComboBoxAttachment> (apvts, "seqRate", seqRateCombo);
    seqModeAttachment = std::make_unique<ComboBoxAttachment> (apvts, "seqMode", seqModeCombo);

    // The pattern row (LENGTH, KEY, SCALE, TOOLS, ENTER, UNDO), one component; see PatternRow.h.
    content.addAndMakeVisible (patternRow);
    content.addAndMakeVisible (chordBox);       // v1.16.2: CHORD, right of the pattern row
    content.addAndMakeVisible (chordStepsButton);   // v1.17.0: STEPS, right of CHORD
    content.addAndMakeVisible (chordReadout);

    content.addAndMakeVisible (stepGrid);

    setUpLinearSlider (seqSwingSlider, neon::amber);
    seqSwingAttachment = std::make_unique<SliderAttachment> (apvts, "seqSwing", seqSwingSlider);
    setUpReadout (seqSwingReadout, neon::amber, juce::Justification::centredRight);

    setUpLinearSlider (seqGateSlider, neon::amber);
    seqGateAttachment = std::make_unique<SliderAttachment> (apvts, "seqGate", seqGateSlider);
    setUpReadout (seqGateReadout, neon::amber, juce::Justification::centredRight);
    seqSwingSlider.setTooltip ("Swing: delays every second step, by up to half a step at 100%, for a shuffle. "
                               "0% plays straight; about 67% is a triplet feel.");
    seqGateSlider.setTooltip ("Gate: how long each note lasts, as a share of one step. Low values are short "
                              "and staccato; 100% holds each note until the next one starts (legato).");

    // Hints for the last controls that had none (EditorTests now requires one on every
    // parameter's control).
    waveformCombo.setTooltip ("Waveform: the oscillator's basic shape. Sine is a pure tone; square, triangle and "
                              "sawtooth add harmonics, the sawtooth the most");
    seqTempoSlider.setTooltip ("Tempo of the sequencer (and of a synced LFO) when it does not follow the host: "
                               "SYNC off, or the Standalone");

    // "?" opens the user manual (v1.17.1; it opened the quick-help page before): the installed PDF when
    // it is found, else the manual on GitHub. v1.18 "Show me the code" will need a new home for its
    // links: the manual's control entries or the hover hints.
    helpButton.setTooltip ("Open the user manual");
    helpButton.setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
    helpButton.setColour (juce::TextButton::buttonOnColourId, neon::cyan.withAlpha (0.25f));
    helpButton.setColour (juce::TextButton::textColourOffId,  neon::cyan);
    helpButton.setColour (juce::TextButton::textColourOnId,   neon::cyan);
    helpButton.setColour (juce::ComboBox::outlineColourId,    neon::cyan.withAlpha (0.6f));
    helpButton.onClick = [this] { openManual(); };
    content.addAndMakeVisible (helpButton);

    // SCANLINES: a view setting saved with the session, like SCOPE / SPECTRUM.
    scanlinesButton.setClickingTogglesState (true);
    scanlinesButton.setTooltip ("The CRT's scanlines on or off");
    scanlinesButton.setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
    scanlinesButton.setColour (juce::TextButton::buttonOnColourId, neon::cyan.withAlpha (0.25f));
    scanlinesButton.setColour (juce::TextButton::textColourOffId,  neon::cyan.withAlpha (0.55f));
    scanlinesButton.setColour (juce::TextButton::textColourOnId,   neon::cyan);
    scanlinesButton.setColour (juce::ComboBox::outlineColourId,    neon::cyan.withAlpha (0.6f));
    scanlinesButton.onClick = [this] { setScanlines (scanlinesButton.getToggleState()); };
    content.addAndMakeVisible (scanlinesButton);

    // The preset bar (PresetBar.h) and HOLD.
    content.addAndMakeVisible (presetBar);
    holdButton.setClickingTogglesState (true);
    holdButton.setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
    holdButton.setColour (juce::TextButton::buttonOnColourId, neon::cyan.withAlpha (0.25f));
    holdButton.setColour (juce::TextButton::textColourOffId,  neon::cyan.withAlpha (0.55f));
    holdButton.setColour (juce::TextButton::textColourOnId,   neon::cyan);
    holdButton.setColour (juce::ComboBox::outlineColourId,    neon::cyan.withAlpha (0.6f));
    holdButton.setTooltip ("Hold: keys keep sounding after you let go, until HOLD is switched off");
    content.addAndMakeVisible (holdButton);
    holdAttachment = std::make_unique<ButtonAttachment> (apvts, "hold", holdButton);

    // v1.12.0 "Fourier": CUSTOM and NAIVE are parameters; DRAW is the editor's, saved with its view.
    for (auto* b : { &customButton, &naiveButton, &drawButton })
    {
        b->setClickingTogglesState (true);
        b->setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
        b->setColour (juce::TextButton::buttonOnColourId, neon::cyan.withAlpha (0.25f));
        b->setColour (juce::TextButton::textColourOffId,  neon::cyan.withAlpha (0.55f));
        b->setColour (juce::TextButton::textColourOnId,   neon::cyan);
        b->setColour (juce::ComboBox::outlineColourId,    neon::cyan.withAlpha (0.6f));
        content.addChildComponent (*b);
    }
    customButton.setTooltip ("Custom: play the wave built from up to 32 harmonics (the HARMONICS view) instead of WAVEFORM");
    naiveButton.setTooltip ("Naive: no band-limiting, so harmonics above half the sample rate fold back as aliasing");
    drawButton.setTooltip ("Draw: with CUSTOM on, draw one cycle in the strip; off, clicks toggle CHOP's steps");
    customAttachment = std::make_unique<ButtonAttachment> (apvts, "custom", customButton);
    naiveAttachment  = std::make_unique<ButtonAttachment> (apvts, "naive", naiveButton);
    drawButton.onClick = [this] { setDrawMode (drawButton.getToggleState()); };

    // The pages (the middle row) and their tabs in the header; see Page.h.
    pages[0] = std::make_unique<PlayPage> (synthProcessor, apvts);
    pages[1] = std::make_unique<FeedbackPage> (synthProcessor, apvts);
    pages[2] = std::make_unique<FxPage> (synthProcessor, apvts);
    pages[grainPageIndex] = std::make_unique<GrainPage> (synthProcessor, apvts);
    for (auto& page : pages)
    {
        content.addChildComponent (*page);
        page->onBackdropChanged = [this] (juce::Rectangle<int> area)
        {
            backdrop.invalidate();
            content.repaint (area);
        };
    }
    pageBar.onChoose = [this] (int page) { setPage (page); };
    content.addAndMakeVisible (pageBar);

    content.addAndMakeVisible (midiLearnOverlay);   // over the controls (right-clicks only)
    content.addChildComponent (scanlines);     // added last, over everything; clicks pass through it

    // Component IDs: a control attached to a parameter carries that parameter's ID, and the
    // views and buttons carry the names below. EditorTests finds everything by these IDs
    // alone, so any layout that keeps them passes the same tests.
    const std::pair<juce::Component*, const char*> ids[] = {
        { &waveformCombo, "waveform" }, { &sourceCombo, "source" }, { &smpLoopCombo, "smpLoop" },
        { &smpRootKnob, "smpRoot" }, { &smpStartKnob, "smpStart" }, { &smpLoopStartKnob, "smpLoopStart" },
        { &smpLoopEndKnob, "smpLoopEnd" }, { &smpXfadeKnob, "smpXfade" },
        { &grPosKnob, "grPos" }, { &grScanKnob, "grScan" }, { &grSizeKnob, "grSize" },
        { &grDensityKnob, "grDensity" }, { &grSprayKnob, "grSpray" }, { &grJitterKnob, "grJitter" },
        { &chopOvertoneKnob, "chopOvertone" }, { &chopCombKnob, "chopComb" }, { &noiseKnob, "noiseLevel" },
        { &foldDriveKnob, "foldDrive" }, { &foldMixKnob, "foldMix" }, { &foldVelKnob, "foldVel" },
        { &gainSlider, "gain" }, { &widthSlider, "width" }, { &meter, "meter" },
        { &characterCombo, "characterType" }, { &characterMixSlider, "characterMix" },
        { &seqOnButton, "seqOn" }, { &seqSyncButton, "seqSync" }, { &seqTempoSlider, "seqTempo" },
        { &seqRateCombo, "seqRate" }, { &seqModeCombo, "seqMode" }, { &seqSwingSlider, "seqSwing" },
        { &seqGateSlider, "seqGate" },
        { &sampleView, "sampleView" }, { &shapeView, "shapeView" }, { &stepGrid, "stepGrid" },
        { &oscilloscope, "scopeView" }, { &spectrum, "spectrumView" },
        { &scopeButton, "scopeButton" }, { &spectrumButton, "spectrumButton" },
        { &harmonicsButton, "harmonicsButton" }, { &harmonicsView, "harmonicsView" },
        { &customButton, "custom" }, { &naiveButton, "naive" }, { &drawButton, "drawButton" },
        { &loadButton, "loadButton" }, { &padButton, "padButton" },
        { &voiceLeds, "voiceCount" }, { &helpButton, "helpButton" },
        { &scanlinesButton, "scanlinesButton" }, { &scanlines, "scanlines" },
        { &presetBar, "presetBar" }, { &holdButton, "hold" },
        { &ringRatioKnob, "ringRatio" }, { &ringHzKnob, "ringHz" }, { &ringTrackButton, "ringTrack" },
        { &ringMixKnob, "ringMix" }, { &fmIndexKnob, "fmIndex" }, { &fmVelKnob, "fmVel" },
        { &sourceTabButton, "sourceTabButton" }, { &ringTabButton, "ringTabButton" } };
    // (the pattern row gives its six controls their IDs, seqLength ... seqUndo, itself;
    // Each page its own controls', and the PageBar its tabs'.)
    for (const auto& [component, id] : ids)
        component->setComponentID (id);

    // The chosen view, page and tabs are GUI state, saved with the plugin's state but not automatable
    // (the envelope tab is the PLAY page's).
    setView ((int) apvts.state.getProperty (viewPropertyId, 0));
    setDrawMode ((bool) apvts.state.getProperty (drawPropertyId, false));
    setSourceTab ((int) apvts.state.getProperty (sourceTabPropertyId, 0));
    setScanlines ((bool) apvts.state.getProperty (neon::crt::scanlinesPropertyId, true));

    setPage ((int) apvts.state.getProperty (pagePropertyId, 0));   // shows the page and lays it out
    layout();

    // 75% to 150%, fixed aspect ratio; opens at the largest of 75% and 100% that fits the screen.
    setResizable (true, true);
    setResizeLimits (baseWidth * 3 / 4, baseHeight * 3 / 4, baseWidth * 3 / 2, baseHeight * 3 / 2);
    getConstrainer()->setFixedAspectRatio ((double) baseWidth / (double) baseHeight);
    const float openScale = openingScale();
    setSize (juce::roundToInt ((float) baseWidth * openScale), juce::roundToInt ((float) baseHeight * openScale));

    // While the editor was closed the scope FIFO filled up with old audio;
    // throw it away so the first frame shows what is playing now.
    while (synthProcessor.drainScope (scratchLeft.data(), scratchRight.data(), (int) scratchLeft.size()) > 0) {}

    updateReadouts();
    startTimerHz (timerHz);
}

juce::File NeonSynthEditor::findInstalledManual() const
{
    const auto name = "NeonSynth-User-Manual-" + juce::String (NEONSYNTH_VERSION_STRING) + ".pdf";
    for (const auto& folder : manualFolders)
        if (const auto file = folder.getChildFile (name); file.existsAsFile())
            return file;
    return {};
}

void NeonSynthEditor::openManual()
{
    if (const auto pdf = findInstalledManual(); pdf != juce::File())
        openUrl (juce::URL (pdf));
    else
        openUrl (juce::URL (manualOnGitHub));
}

NeonSynthEditor::~NeonSynthEditor()
{
    stopTimer();   // the Timer base outlives our members; make sure no tick can arrive mid-teardown
    content.setLookAndFeel (nullptr);   // before crtLook goes, while every control still exists
}

void NeonSynthEditor::resized()
{
    // Everything is laid out in design units inside "content"; the window just scales it.
    content.setBounds (0, 0, baseWidth, baseHeight);
    content.setTransform (juce::AffineTransform::scale (scale()));
}

bool NeonSynthEditor::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey && midiLearnOverlay.cancelArm())
        return true;
    if (patternRow.handleUndoKey (key)) return true;   // Ctrl+Z, pattern undo
    // Ctrl+1 .. Ctrl+4 show PLAY, FEEDBACK, FX, GRAIN.
    if (key.getModifiers() == juce::ModifierKeys::commandModifier)
        for (int page = 0; page < numPages; ++page)
            if (key.getKeyCode() == '1' + page)
            {
                setPage (page);
                return true;
            }
    if (stepKeys.keyPressed (key))   // Q-I, A-K: a step's note while held
    {
        stepGrid.setHeldSteps (stepKeys.getHeldSteps());
        return true;
    }
    return AudioProcessorEditor::keyPressed (key);
}

bool NeonSynthEditor::keyStateChanged (bool isKeyDown)
{
    if (stepKeys.keyStateChanged())
    {
        stepGrid.setHeldSteps (stepKeys.getHeldSteps());
        return true;
    }
    return AudioProcessorEditor::keyStateChanged (isKeyDown);
}

void NeonSynthEditor::updateStepKeys()
{
    // In the Standalone the window is NeonSynth's alone, so the editor takes the keyboard
    // whenever nothing else has it; in a DAW it has it only after a click in the window.
    if (synthProcessor.wrapperType == juce::AudioProcessor::wrapperType_Standalone && isShowing()
        && juce::Process::isForegroundProcess() && juce::Component::getCurrentlyFocusedComponent() == nullptr)
        grabKeyboardFocus();

    // A key let go of while the window did not have the keyboard sends it no event.
    if (stepKeys.getHeldSteps() != 0 && ! hasKeyboardFocus (true))
        stepKeys.releaseAll();
    stepKeys.keyStateChanged();
    stepGrid.setHeldSteps (stepKeys.getHeldSteps());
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
    // The page tabs after SCANLINES; the preset box narrower (130 of 166) and everything moved left:
    // [<] box [>] [SAVE] [HOLD] [SCANLINES] [PLAY] [FEEDBACK] [FX] [GRAIN] "16 V" and the lights, then [?].
    // v1.16.5: the GRAIN tab's 62 units come from the preset bar (30: SAVE 50, the name 120) and the lights (32).
    presetBar.setBounds (228, 26, 242, 32);
    holdButton.setBounds (474, 26, 52, 32);
    scanlinesButton.setBounds (530, 26, 84, 32);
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
    oscilloscope.setBounds (444, 128, 492, 204);
    spectrum.setBounds (444, 128, 492, 204);
    harmonicsView.setBounds (444, 128, 492, 204);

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
    chordBox.setBounds (1092, 690, 100, 24);
    chordStepsButton.setBounds (1196, 690, 52, 24);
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

bool NeonSynthEditor::isSampleFile (const juce::String& path)
{
    return juce::File (path).hasFileExtension ("wav;aif;aiff;flac");
}

void NeonSynthEditor::chooseSampleFile()
{
    chooser = std::make_unique<juce::FileChooser> ("Load a sample", juce::File(), "*.wav;*.aif;*.aiff;*.flac");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this] (const juce::FileChooser& fc)
                          {
                              if (const auto file = fc.getResult(); file.existsAsFile())
                                  synthProcessor.loadSampleFileAsync (file);
                          });
}

bool NeonSynthEditor::isInterestedInFileDrag (const juce::StringArray& files)
{
    return files.size() == 1 && isSampleFile (files[0]);
}

void NeonSynthEditor::filesDropped (const juce::StringArray& files, int, int)
{
    if (files.size() == 1 && isSampleFile (files[0]))
        synthProcessor.loadSampleFileAsync (juce::File (files[0]));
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

void NeonSynthEditor::setScanlines (bool on)
{
    scanlines.setVisible (on);
    scanlinesButton.setToggleState (on, juce::dontSendNotification);
    apvts.state.setProperty (neon::crt::scanlinesPropertyId, on, nullptr);
}

void NeonSynthEditor::setView (int view)
{
    view = juce::jlimit (0, 2, view);
    oscilloscope.setVisible (view == 0);
    spectrum.setVisible (view == 1);
    harmonicsView.setVisible (view == 2);
    scopeButton.setToggleState (view == 0, juce::dontSendNotification);
    spectrumButton.setToggleState (view == 1, juce::dontSendNotification);
    harmonicsButton.setToggleState (view == 2, juce::dontSendNotification);
    apvts.state.setProperty (viewPropertyId, view, nullptr);
}

void NeonSynthEditor::setDrawMode (bool on)
{
    drawButton.setToggleState (on, juce::dontSendNotification);
    shapeView.setDrawMode (on);
    apvts.state.setProperty (drawPropertyId, on, nullptr);
}

void NeonSynthEditor::setPage (int page)
{
    page = juce::jlimit (0, numPages - 1, page);
    pageBar.setShown (page);
    apvts.state.setProperty (pagePropertyId, page, nullptr);
    const bool changed = std::exchange (shownPage, page) != page;
    for (int i = 0; i < numPages; ++i)
        pages[(size_t) i]->setVisible (i == page);
    if (changed || ! pageLaidOut[(size_t) page])
    {
        pages[(size_t) page]->layoutPage();   // laid out only while shown
        pageLaidOut[(size_t) page] = true;
        pages[(size_t) page]->refresh();
        backdrop.invalidate();   // the middle row's panels and labels
        content.repaint (Page::area.expanded (8));
    }
}

void NeonSynthEditor::setSourceTab (int tab)
{
    tab = juce::jlimit (0, 1, tab);
    sourceTabButton.setToggleState (tab == 0, juce::dontSendNotification);
    ringTabButton.setToggleState (tab == 1, juce::dontSendNotification);
    apvts.state.setProperty (sourceTabPropertyId, tab, nullptr);
    if (std::exchange (sourceTab, tab) != tab && getWidth() > 0)
    {
        layoutKnobRow();
        backdrop.invalidate();   // the knob names change
        content.repaint (juce::Rectangle<int> (16, 500, 400, 130));
    }
}

void NeonSynthEditor::updateRingControls()
{
    const float ratioAlpha = ringTrackOn ? 1.0f : unusedAlpha, hzAlpha = ringTrackOn ? unusedAlpha : 1.0f;
    const float indexAlpha = fmIndexUsable ? 1.0f : unusedAlpha;
    const bool changed = ringRatioKnob.getAlpha() != ratioAlpha || ringHzKnob.getAlpha() != hzAlpha || fmIndexKnob.getAlpha() != indexAlpha;
    ringRatioKnob.setAlpha (ratioAlpha);
    ringRatioReadout.setAlpha (ratioAlpha);
    ringHzKnob.setAlpha (hzAlpha);
    ringHzReadout.setAlpha (hzAlpha);
    fmIndexKnob.setAlpha (indexAlpha);
    fmIndexReadout.setAlpha (indexAlpha);
    fmVelKnob.setAlpha (indexAlpha);   // VEL -> FM INDEX is unused where INDEX is
    fmVelReadout.setAlpha (indexAlpha);
    fmIndexKnob.setTooltip (fmIndexUsable
        ? "Index: FM depth, how far the carrier swings the oscillator's phase (in radians). Higher values add more and "
          "brighter sidebands, from a gentle shimmer to bells and growls. 0 switches FM off"
        : "Index: FM acts on the Oscillator and Random sources only (it swings their phase); Sample and Granular ignore it. "
          "Use MIX for them");
    if (changed && sourceTab == 1 && getWidth() > 0)
    {
        backdrop.invalidate();   // the dimmed names
        content.repaint (juce::Rectangle<int> (16, 500, 400, 130));
    }
}

int NeonSynthEditor::voiceCount() const
{
    return voiceCountValue != nullptr ? juce::roundToInt (voiceCountValue->load()) : NeonSynthProcessor::numVoices;
}

void NeonSynthEditor::updateReadouts()
{
    const auto set = [] (juce::Label& label, const juce::String& text)
    {
        label.setText (text, juce::dontSendNotification);   // repaints only if the text changed
    };

    const float gainDb = gainValue->load();
    set (gainReadout,  (gainDb > 0.0f ? "+" : "") + juce::String (gainDb, 1) + " dB");
    set (widthReadout, juce::String (juce::roundToInt (widthValue->load() * 100.0f)) + "%");
    set (characterMixReadout, juce::String (juce::roundToInt (characterMixValue->load())) + "%");

    // Shows the tempo actually in use: the host's while following it, otherwise the TEMPO slider.
    set (seqTempoReadout, synthProcessor.isSequencerFollowingHost()
                              ? "HOST " + juce::String (synthProcessor.getSequencerTempo(), 1)
                              : juce::String (seqTempoValue->load(), 1) + " BPM");
    set (seqSwingReadout, juce::String (juce::roundToInt (seqSwingValue->load() * 100.0f)) + "%");
    set (seqGateReadout,  juce::String (juce::roundToInt (seqGateValue->load() * 100.0f)) + "%");

    set (voiceCountReadout, voiceCount() == 1 ? juce::String ("MONO") : juce::String (voiceCount()) + " V");   // Shorter, for the note names

    const auto percent = [] (float v) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; };
    set (smpRootReadout,      juce::MidiMessage::getMidiNoteName (juce::roundToInt (smpRootValue->load()), true, true, 4));
    set (smpStartReadout,     percent (smpStartValue->load()));
    set (smpLoopStartReadout, percent (smpLoopStartValue->load()));
    set (smpLoopEndReadout,   percent (smpLoopEndValue->load()));
    set (smpXfadeReadout,     juce::String (juce::roundToInt (smpXfadeValue->load())) + " ms");

    const float scan = grScanValue->load();
    set (grPosReadout,     percent (grPosValue->load()));
    set (grScanReadout,    GrainPage::scanText (scan, grScanSyncValue->load() > 0.5f));   // SCAN SYNC: a note length
    grScanReadout.setAlpha (grFreezeValue->load() > 0.5f ? 0.55f : 1.0f);              // FREEZE: set, but held
    set (grSizeReadout,    juce::String (juce::roundToInt (grSizeValue->load())) + " ms");
    set (grDensityReadout, juce::String (juce::roundToInt (grDensityValue->load())) + "/s");
    set (grSprayReadout,   percent (grSprayValue->load()));
    set (grJitterReadout,  juce::String (juce::roundToInt (grJitterValue->load())) + " ct");

    set (chopOvertoneReadout, juce::String (juce::roundToInt (chopOvertoneValue->load())) + "%");
    set (chopCombReadout,     "x" + juce::String (juce::roundToInt (chopCombValue->load())));
    set (noiseReadout,        juce::String (juce::roundToInt (noiseValue->load())) + "%");
    set (foldDriveReadout,    juce::String (foldDriveValue->load(), 1));
    set (foldMixReadout,      juce::String (juce::roundToInt (foldMixValue->load())) + "%");
    const float foldVelNow = foldVelValue->load();
    set (foldVelReadout,      (foldVelNow > 0.0f ? "+" : "") + juce::String (foldVelNow, 1));

    set (ringRatioReadout, juce::String (ringRatioValue->load(), 2) + "x");
    set (ringHzReadout,    neon::formatHz (ringHzValue->load()));
    set (ringTrackReadout, ringTrackValue->load() >= 0.5f ? "on" : "off");
    set (ringMixReadout,   juce::String (juce::roundToInt (ringMixValue->load())) + "%");
    const float fmIndexNow = fmIndexValue->load();
    set (fmIndexReadout,   juce::String (fmIndexNow, fmIndexNow < 1.0f ? 2 : 1));
    const float fmVelNow = fmVelValue->load();
    set (fmVelReadout,     (fmVelNow > 0.0f ? "+" : "") + juce::String (fmVelNow, fmVelNow < 1.0f && fmVelNow > -1.0f ? 2 : 1));

    const auto status = synthProcessor.getSampleStatus();
    // Re-fitted only when the text or the label's size changes (it measures glyphs).
    const auto details = "  " + juce::String (status.seconds, 1) + " s  " + formatSampleRate (status.sampleRate);
    if (status.name + details != fittedFor || sampleNameLabel.getWidth() != fittedWidth)
    {
        fittedFor   = status.name + details;
        fittedWidth = sampleNameLabel.getWidth();
        set (sampleNameLabel, fitSampleName (status.name, details));
    }
    sampleNameLabel.setTooltip (status.path.isNotEmpty() ? status.path : status.name);
    set (sampleStatusLabel, status.loading ? juce::String ("loading...") : status.problem);
}

void NeonSynthEditor::timerCallback()
{
    const int n = synthProcessor.drainScope (scratchLeft.data(), scratchRight.data(), (int) scratchLeft.size());

    // Scope and spectrum show the mid signal (L + R) / 2.
    for (int i = 0; i < n; ++i)
        scratchMid[(size_t) i] = 0.5f * (scratchLeft[(size_t) i] + scratchRight[(size_t) i]);
    history.push (scratchMid.data(), n);

    meter.update (scratchLeft.data(), scratchRight.data(), n, timerHz);

    const auto& voices = synthProcessor.getVoiceViews();
    float lowestHz = 0.0f;
    for (const auto& v : voices)
    {
        const float hz = v.frequencyHz.load (std::memory_order_relaxed);
        if (v.active.load (std::memory_order_relaxed) && hz > 0.0f && (lowestHz == 0.0f || hz < lowestHz))
            lowestHz = hz;
    }

    const double sampleRate = synthProcessor.getSampleRate();
    if (oscilloscope.isVisible())
        oscilloscope.update (history, sampleRate, lowestHz);
    else
    {
        spectrum.update (history, sampleRate, cutoffValue->load(), filterValue->load() >= 0.5f,
                         juce::roundToInt (filterModeValue->load()), filterResValue->load() * 0.01f);
        spectrum.setAliasSource (aliasSourceNow (lowestHz));
        spectrum.setCarrierHz (carrierHzNow (lowestHz));
    }

    voiceLeds.update (voices);
    voiceLeds.setLimit (voiceCount());
    chordReadout.refresh (midiLearnOverlay.tick());   // MIDI learn's status, while armed, replaces the chord

    pages[(size_t) shownPage]->refresh();   // the page shown (PLAY: the envelopes, the LFO, the wheels, the cutoff band)
    stepGrid.refresh();   // pattern + playhead
    updateStepKeys();     // held step keys
    sampleView.refresh(); // sample, markers, playheads
    shapeView.refresh();  // the sculpted cycle, CHOP's steps
    harmonicsView.refresh();
    updateReadouts();
    synthProcessor.freeReplacedSamples();   // a sample replaced while notes played it, once they have ended
    patternRow.forgetHistoryIfStateLoaded();
}

float NeonSynthEditor::carrierHzNow (float lowestHz) const
{
    if (ringMixValue->load() <= 0.0f && fmIndexValue->load() <= 0.0f)
        return 0.0f;   // both stages off: no carrier
    if (ringTrackValue->load() < 0.5f)
        return ringHzValue->load();
    return lowestHz > 0.0f ? ringRatioValue->load() * lowestHz : 0.0f;   // the lowest note's, as the aliasing marks use
}

SpectrumView::AliasSource NeonSynthEditor::aliasSourceNow (float lowestHz) const
{
    SpectrumView::AliasSource a;
    const bool oscillatorPlays = lowestHz > 0.0f && juce::roundToInt (sourceValue->load()) == (int) NeonSynthVoice::Source::oscillator;
    a.shown = naiveValue->load() >= 0.5f && oscillatorPlays;
    a.ringShown = ringMixValue->load() > 0.0f && oscillatorPlays;
    if (! a.shown && ! a.ringShown)
        return a;   // nothing else matters: comparing equal, it costs no recomputation
    a.naive = naiveValue->load() >= 0.5f;
    if (a.ringShown)
    {
        a.ringMix = ringMixValue->load() * 0.01f;
        a.carrierHz = carrierHzNow (lowestHz);
    }
    a.fundamentalHz = lowestHz;
    a.custom    = customValue->load() >= 0.5f;
    a.waveform  = juce::roundToInt (waveformValue->load());
    a.harmonics = juce::roundToInt (harmonicsValue->load());
    if (a.custom)
        a.levels = synthProcessor.getHarmonicSpectrum().levels;
    return a;
}

// The processor's editor is made here, so NeonSynthProcessor.cpp needs no GUI header.
juce::AudioProcessorEditor* NeonSynthProcessor::createEditor()
{
    return new NeonSynthEditor (*this);
}
