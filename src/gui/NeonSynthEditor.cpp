// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

// The editor's construction and teardown, compiled once here instead of in every file that
// includes NeonSynthEditor.h. The header keeps the class, its members and the one-line
// helpers. Layout and painting are in NeonSynthEditorLayout.cpp; the timer, the keys, files
// and the page, view and source switches in NeonSynthEditorEvents.cpp (split in v1.17.1,
// code moved unchanged).

#include "plugin/NeonSynthProcessor.h"
#include "gui/NeonSynthEditor.h"
#include "gui/UpdateNotice.h"
#include "gui/RecordControls.h"
#include "gui/Visualizer.h"
#include "gui/Lattice.h"

NeonSynthEditor::NeonSynthEditor (NeonSynthProcessor& p)
    : AudioProcessorEditor (&p), synthProcessor (p), apvts (p.getAPVTS()), harmonicsView (p, p.getAPVTS()),
      sampleView (p, p.getAPVTS()), shapeView (p, p.getAPVTS()), stepGrid (p)
{
    // Where the installer puts the manual: beside the Standalone (also the folder of this module in a
    // standalone build), and the install folder from the uninstall key (the VST3 sits in Common Files).
    manualFolders.add (juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory());
   #if JUCE_WINDOWS
    if (const auto where = juce::WindowsRegistry::getValue ("HKEY_LOCAL_MACHINE\\Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\NeonSynth\\InstallLocation",
                                                               {}, juce::WindowsRegistry::WoW64_32bit);   // NSIS (32-bit, no SetRegView 64) writes the 32-bit view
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
    smpXfadeKnob.setTooltip ("Crossfade: how long the loop's end is blended into its start, to hide a click at the join");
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
            using Source = VoiceInfo::Source;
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
    scopeButton.setTooltip ("SCOPE: show the sound as a wave over time");
    spectrumButton.setTooltip ("SPECTRUM: show how loud each frequency is, with the filter's response over it");
    harmonicsButton.setTooltip ("HARMONICS: build the oscillator's wave from up to 32 harmonics, or watch BUILD add them one by one");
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
    if (auto* characterChoice = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("characterType")))
        characterCombo.addItemList (characterChoice->choices, 1);   // the parameter's names (VolterraCharacters::names), in its order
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
    seqOnButton.setTooltip ("Run: start or stop the step sequencer");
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
    seqRateCombo.setTooltip ("Step length: the note value of one step, at the tempo. Shorter values run the pattern faster");
    seqModeCombo.setTooltip ("Layer: sequencer + keyboard.  Replace: keyboard ignored.  "
                             "Transpose: the pattern plays while a key is held, shifted by (key - C4).");
    seqRateAttachment = std::make_unique<ComboBoxAttachment> (apvts, "seqRate", seqRateCombo);
    seqModeAttachment = std::make_unique<ComboBoxAttachment> (apvts, "seqMode", seqModeCombo);

    // The pattern row (LENGTH, KEY, SCALE, TOOLS, ENTER, UNDO), one component; see PatternRow.h.
    content.addAndMakeVisible (patternRow);
    content.addAndMakeVisible (chordBox);       // v1.16.2: CHORD, right of the pattern row
    content.addAndMakeVisible (chordStepsButton);   // v1.17.0: STEPS, right of CHORD
    arpControls.addTo (content);                // v1.18.3: ARP and ARP OCT, between FIND and CHORD
    content.addAndMakeVisible (chordReadout);
    content.addAndMakeVisible (scaleFinder);    // v1.18.2: FIND, right of UNDO
    scaleFinder.onPick = [this] { patternRow.fillPatternWithScale(); };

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
    helpButton.onClick = [this]
    {
        if (updateNotice == nullptr)
            openManual();   // a plug-in: the manual, as before v1.18.2
        else
            createHelpMenu().showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&helpButton).withMinimumWidth (260),
                                            [safe = juce::Component::SafePointer<NeonSynthEditor> (this)] (int item)
                                            {
                                                if (safe != nullptr)
                                                    safe->helpMenuItemChosen (item);
                                            });
    };
    content.addAndMakeVisible (helpButton);

    // SCANLINES: a view setting saved with the session, like SCOPE / SPECTRUM. v1.18.2: in the view's
    // tab row beside [CODE], drawn as it is (A/B compare took its place in the header).
    scanlinesButton.setClickingTogglesState (true);
    scanlinesButton.setTooltip ("The CRT's scanlines on or off");
    scanlinesButton.setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
    scanlinesButton.setColour (juce::TextButton::buttonOnColourId, neon::cyan.withAlpha (0.16f));
    scanlinesButton.setColour (juce::TextButton::textColourOffId,  neon::cyan.withAlpha (0.55f));
    scanlinesButton.setColour (juce::TextButton::textColourOnId,   neon::phosphorOf (neon::cyan));
    scanlinesButton.setColour (juce::ComboBox::outlineColourId,    neon::cyan.withAlpha (0.70f));
    scanlinesButton.onClick = [this] { setScanlines (scanlinesButton.getToggleState()); };
    content.addAndMakeVisible (scanlinesButton);

    // The preset bar (PresetBar.h), A/B compare (AbCompare.h, v1.18.2) and HOLD.
    content.addAndMakeVisible (presetBar);
    content.addAndMakeVisible (abCompare);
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

    // v1.18.2: the Standalone's update notice, over the top of the scope's trace area. A plug-in
    // never creates it, so it never goes online.
    if (synthProcessor.wrapperType == juce::AudioProcessor::wrapperType_Standalone)
    {
        lattice = std::make_unique<Lattice> (*this);
        updateNotice = std::make_unique<UpdateNotice>();
        updateNotice->setComponentID ("updateNotice");
        content.addChildComponent (*updateNotice);
        helpButton.setTooltip ("Help: the 3D visualizer, the user manual, update checks");
        visualizer = std::make_unique<Visualizer> (synthProcessor, crtLook);   // v1.18.4: opened from the "?" menu
        if (auto* recorder = synthProcessor.getRecorder())   // v1.18.2: Record what you play, the strip over the logo
        {
            recordControls = std::make_unique<RecordControls> (*recorder, synthProcessor.getPresetManager(), updateNotice->getSettings(),
                                                               [this] { return synthProcessor.getSampleRate(); });
            content.addChildComponent (recordControls->strip);
            helpButton.setTooltip ("Help: record what you play, the 3D visualizer, the user manual, update checks");
        }
    }

    // v1.18.0: the code panel, over the views and pages and under the update notice.
    content.addChildComponent (codePanel);
    if (updateNotice != nullptr)
        updateNotice->toFront (false);
    codePanel.ignoreGesture = [this] (int index)
    {
        // HARMONICS' own count, drawn inside the display the panel would cover.
        const auto& params = synthProcessor.getParameters();
        const auto* param = dynamic_cast<const juce::AudioProcessorParameterWithID*> (params[index]);
        return param != nullptr && param->paramID == "harmonics" && harmonicsView.isVisible();
    };
    codeButton.setClickingTogglesState (true);
    codeButton.setTooltip ("CODE: show the C++ behind a control when you move it. The wheel scrolls the file, Esc closes the panel");
    codeButton.setTitle ("Code panel");
    codeButton.setColour (juce::TextButton::buttonColourId,   juce::Colours::transparentBlack);
    codeButton.setColour (juce::TextButton::buttonOnColourId, neon::cyan.withAlpha (0.16f));
    codeButton.setColour (juce::TextButton::textColourOffId,  neon::cyan.withAlpha (0.55f));
    codeButton.setColour (juce::TextButton::textColourOnId,   neon::phosphorOf (neon::cyan));
    codeButton.setColour (juce::ComboBox::outlineColourId,    neon::cyan.withAlpha (0.70f));
    codeButton.onClick = [this] { setCodePanel (codeButton.getToggleState()); };
    content.addAndMakeVisible (codeButton);

    if (recordControls != nullptr)
        content.addChildComponent (recordControls->dialog);   // v1.18.2: the take's Save dialog, over all but MIDI learn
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
        { &codeButton, "codeButton" }, { &codePanel, "codePanel" },
        { &presetBar, "presetBar" }, { &abCompare, "abCompare" }, { &holdButton, "hold" },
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
    setCodePanel ((bool) apvts.state.getProperty (codePanelPropertyId, true));
    auto& slow = oscilloscope.getSlow();   // v1.18.2 SLOW, a view setting like [CODE]
    slow.setRate ((int) apvts.state.getProperty (slowRatePropertyId, SlowScopeModel::defaultRate), juce::dontSendNotification);
    slow.onRateChanged = [this] (int hz) { apvts.state.setProperty (slowRatePropertyId, hz, nullptr); };
    slow.onSlowChanged = [this] (bool on) { setSlowView (on); };
    setSlowView ((bool) apvts.state.getProperty (slowViewPropertyId, false));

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
    arpControls.refresh (synthProcessor.isArpOn(), seqModeCombo, chordStepsButton, unusedAlpha);
    startTimerHz (timerHz);

    if (updateNotice != nullptr)
        updateNotice->checkAtStart();   // a background thread; silent unless a newer release exists
}

juce::PopupMenu NeonSynthEditor::createHelpMenu() const
{
    juce::PopupMenu menu;
    if (recordControls != nullptr)   // v1.18.2: Record first; its text follows the recorder (Stop while recording)
    {
        menu.addItem (recordControls->recordMenuItem (helpRecord));
        menu.addItem (recordControls->folderMenuItem (helpRecordingsFolder));
        menu.addSeparator();
    }
    if (visualizer != nullptr)
    {
        menu.addItem (helpVisualizer, "Open the visualizer");
        menu.addSeparator();
    }
    menu.addItem (helpOpenManual, "Open the user manual");
    if (updateNotice != nullptr)
    {
        menu.addSeparator();
        menu.addItem (helpCheckAtStart, "Check for updates at start", true, updateNotice->getSettings().checksAtStart());
        menu.addItem (helpCheckNow, "Check for updates now", ! updateNotice->isChecking());
    }
    return menu;
}

void NeonSynthEditor::helpMenuItemChosen (int item)
{
    if (item == helpOpenManual)
        openManual();
    else if (updateNotice != nullptr && item == helpCheckAtStart)
        updateNotice->getSettings().setChecksAtStart (! updateNotice->getSettings().checksAtStart());
    else if (updateNotice != nullptr && item == helpCheckNow)
        updateNotice->checkNow();
    else if (recordControls != nullptr && item == helpRecord)
        recordControls->recordOrStop();
    else if (recordControls != nullptr && item == helpRecordingsFolder)
        recordControls->showRecordingsFolder();
    else if (visualizer != nullptr && item == helpVisualizer)
        visualizer->open();
}

NeonSynthEditor::~NeonSynthEditor()
{
    stopTimer();   // the Timer base outlives our members; make sure no tick can arrive mid-teardown
    visualizer.reset();   // its window goes before anything it was fed from
    synthProcessor.setHeardCycleWanted (NeonSynthProcessor::HeardWish::slow, false);   // v1.18.2
    content.setLookAndFeel (nullptr);   // before crtLook goes, while every control still exists
}


// The processor's editor is made here, so NeonSynthProcessor.cpp needs no GUI header.
juce::AudioProcessorEditor* NeonSynthProcessor::createEditor()
{
    return new NeonSynthEditor (*this);
}
