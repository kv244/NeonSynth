// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

// The editor's events: the ? button's manual, keys, sample files, the page, view and source
// switches, the readouts and the timer, moved here unchanged from NeonSynthEditor.cpp in v1.17.1.

#include "plugin/NeonSynthProcessor.h"
#include "gui/NeonSynthEditor.h"
#include "gui/RecordControls.h"
#include "gui/Visualizer.h"
#include "gui/Lattice.h"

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
    if (const auto pdf = findInstalledManual(); pdf != juce::File() && openFile (pdf))
        return;
    openUrl (juce::URL (manualOnGitHub));
}

bool NeonSynthEditor::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey && midiLearnOverlay.cancelArm())
        return true;
    if (key == juce::KeyPress::escapeKey && codePanel.dismiss())   // v1.18.3
        return true;
    if (lattice != nullptr && lattice->take (key))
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
    // whenever nothing else has it; in a DAW it has it only after a click in the window. The window
    // around the editor takes the focus itself when it opens or its title bar is clicked, and has
    // no use for keys, so the editor takes it from there too (issue 197).
    if (synthProcessor.wrapperType == juce::AudioProcessor::wrapperType_Standalone && isShowing()
        && juce::Process::isForegroundProcess())
        if (const auto* focused = juce::Component::getCurrentlyFocusedComponent(); focused == nullptr || focused->isParentOf (this))
            grabKeyboardFocus();

    // A key let go of while the window did not have the keyboard sends it no event.
    if (stepKeys.getHeldSteps() != 0 && ! hasKeyboardFocus (true))
        stepKeys.releaseAll();
    stepKeys.keyStateChanged();
    stepGrid.setHeldSteps (stepKeys.getHeldSteps());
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

void NeonSynthEditor::setScanlines (bool on)
{
    scanlines.setVisible (on);
    scanlinesButton.setToggleState (on, juce::dontSendNotification);
    apvts.state.setProperty (neon::crt::scanlinesPropertyId, on, nullptr);
}

void NeonSynthEditor::setCodePanel (bool on)
{
    codePanel.setOn (on);
    codeButton.setToggleState (on, juce::dontSendNotification);
    apvts.state.setProperty (codePanelPropertyId, on, nullptr);
}

void NeonSynthEditor::setSlowView (bool on)
{
    oscilloscope.getSlow().setSlow (on, juce::dontSendNotification);
    apvts.state.setProperty (slowViewPropertyId, on, nullptr);
    updateSlowView();
}

void NeonSynthEditor::updateSlowView()
{
    const bool shown = oscilloscope.getSlow().isSlow() && oscilloscope.isVisible();
    synthProcessor.setHeardCycleWanted (NeonSynthProcessor::HeardWish::slow, shown);
    codePanel.setBottom (shown ? CodePanel::slowBottom : CodePanel::defaultBottom);   // above SLOW's bar
}

void NeonSynthEditor::setView (int view)
{
    codePanel.hideNow();   // v1.18.0: a new view, a clean display
    view = juce::jlimit (0, 2, view);
    oscilloscope.setVisible (view == 0);
    spectrum.setVisible (view == 1);
    harmonicsView.setVisible (view == 2);
    scopeButton.setToggleState (view == 0, juce::dontSendNotification);
    spectrumButton.setToggleState (view == 1, juce::dontSendNotification);
    harmonicsButton.setToggleState (view == 2, juce::dontSendNotification);
    apvts.state.setProperty (viewPropertyId, view, nullptr);
    updateSlowView();   // v1.18.2: SLOW lives on the SCOPE view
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
    if (changed)
        codePanel.hideNow();   // v1.18.0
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
    if (recordControls != nullptr)
        recordControls->tick (scratchLeft.data(), scratchRight.data(), n);   // v1.18.2: the strip, from the same frames

    const auto& voices = synthProcessor.getVoiceViews();
    float lowestHz = 0.0f;
    for (const auto& v : voices)
    {
        const float hz = v.frequencyHz.load (std::memory_order_relaxed);
        if (v.active.load (std::memory_order_relaxed) && hz > 0.0f && (lowestHz == 0.0f || hz < lowestHz))
            lowestHz = hz;
    }

    // v1.18.2: the HEARD tap read once a tick, for the SHAPE strip, SLOW and the visualizer (one reader).
    const HeardCycle::Frame* heard = synthProcessor.readHeardCycle (heardFrame) ? &heardFrame : nullptr;

    const double sampleRate = synthProcessor.getSampleRate();
    const int source = juce::roundToInt (sourceValue->load());
    const bool sourceIsHeard = source == (int) VoiceInfo::Source::oscillator || source == (int) VoiceInfo::Source::random;   // the tap's sources
    if (visualizer != nullptr)
        visualizer->tick (heard, sourceIsHeard, history, sampleRate, lowestHz);   // v1.18.4
    if (oscilloscope.isVisible())
    {
        oscilloscope.update (history, sampleRate, lowestHz);
        oscilloscope.getSlow().update (heard, lowestHz, sourceIsHeard, juce::Time::getMillisecondCounterHiRes());
    }
    else
    {
        spectrum.update (history, sampleRate, cutoffValue->load(), filterValue->load() >= 0.5f,
                         juce::roundToInt (filterModeValue->load()), filterResValue->load() * 0.01f);
        spectrum.setAliasSource (aliasSourceNow (lowestHz));
        spectrum.setCarrierHz (carrierHzNow (lowestHz));
    }

    voiceLeds.update (voices);
    voiceLeds.setLimit (voiceCount());
    {
        // v1.18.2: KEY and SCALE for the lights' amber and spelling, and the CHORD menu's greyed types.
        const int seqKey = juce::roundToInt (apvts.getRawParameterValue ("seqKey")->load());
        const auto seqScale = (StepSequencer::Scale) juce::roundToInt (apvts.getRawParameterValue ("seqScale")->load());
        voiceLeds.setScale (seqKey, seqScale);
        chordBox.setScale (seqScale);
    }
    arpControls.refresh (synthProcessor.isArpOn(), seqModeCombo, chordStepsButton, unusedAlpha);   // v1.18.3
    chordReadout.refresh (midiLearnOverlay.tick());   // MIDI learn's status, while armed, replaces the chord

    pages[(size_t) shownPage]->refresh();   // the page shown (PLAY: the envelopes, the LFO, the wheels, the cutoff band)
    stepGrid.refresh();   // pattern + playhead
    updateStepKeys();     // held step keys
    sampleView.refresh(); // sample, markers, playheads
    shapeView.refresh (heard);  // the sculpted cycle, CHOP's steps, HEARD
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
    const bool oscillatorPlays = lowestHz > 0.0f && juce::roundToInt (sourceValue->load()) == (int) VoiceInfo::Source::oscillator;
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
