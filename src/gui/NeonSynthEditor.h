// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include "plugin/NeonSynthProcessor.h"
#include "gui/NeonStyle.h"
#include "gui/SignalHistory.h"
#include "gui/ScopeView.h"
#include "gui/SpectrumView.h"
#include "gui/LevelMeter.h"
#include "gui/VoiceLights.h"
#include "gui/CrtLookAndFeel.h"
#include "gui/CrtFrame.h"
#include "gui/SequencerView.h"
#include "gui/PatternRow.h"
#include "gui/StepKeys.h"
#include "gui/SampleView.h"
#include "gui/ShapeView.h"
#include "gui/HarmonicsView.h"
#include "gui/PresetBar.h"
#include "gui/AbCompare.h"
#include "gui/PageBar.h"
#include "gui/PlayPage.h"
#include "gui/FeedbackPage.h"
#include "gui/FxPage.h"
#include "gui/GrainPage.h"
#include "gui/ArpControls.h"
#include "gui/ChordBox.h"
#include "gui/ScaleFinder.h"
#include "gui/ChordReadout.h"
#include "gui/MidiLearnOverlay.h"
#include "gui/CodePanel.h"

class UpdateNotice;
class RecordControls;
class Visualizer;
class Lattice;

/**
    NeonSynth editor.

    Laid out once on a fixed 1280 x 860 design grid. Every control lives in one
    child component ("content") of that size, and the editor scales that component
    to the window with a single transform (fixed aspect ratio, 75% to 150%), so the
    layout needs no scale arithmetic and a font size means pixels at 100%. The
    window opens at 100% if that fits the screen, otherwise at 75%.

    Header: name, the preset bar, HOLD, SCANLINES, the page tabs (PLAY, FEEDBACK, FX, GRAIN;
    Ctrl+1 .. Ctrl+4), voice lights (click one to set how many voices can play), help.
    SOURCE panel: source and waveform, the sample controls (load, built-in pad, loop
    mode), the strip (sample waveform with draggable markers, or the sculpted
    cycle) and the knob row under it. A file can also be dropped anywhere.
    Middle: scope / spectrum, and OUTPUT (stereo width, CHARACTER and its MIX, then
    the gain fader beside the stereo meter).
    The page (Page.h): the row under the scope and OUTPUT. PLAY (PlayPage) has the
    ENVELOPE, FILTER and MODULATION panels; FEEDBACK (FeedbackPage) the feedback loop; FX (FxPage, v1.15.0) the effects;
    GRAIN (GrainPage, v1.16.5) the grain cloud.
    SEQUENCER panel: run / sync / rate / mode / tempo / swing / gate, then the 16 steps.

    The "?" button in the top-right corner opens the user manual: the installed
    NeonSynth-User-Manual-<version>.pdf when it is found, else the manual on GitHub. In the
    Standalone it opens a small menu instead (v1.18.2): Record, the visualizer (v1.18.4), the manual,
    "Check for updates at start" and "Check for updates now"; the Standalone's update notice (UpdateNotice) lies over the top
    of the scope. A plug-in has neither and never goes online.

    A 30 Hz timer drains the processor's lock-free scope FIFO and reads the
    per-voice atomics; it is the only path from audio to GUI. Each view repaints
    only when what it shows has changed, so an idle editor costs almost nothing.

    The code is in NeonSynthEditor.cpp, and so is NeonSynthProcessor::createEditor(),
    so the processor needs no GUI header.
*/
class NeonSynthEditor : public juce::AudioProcessorEditor,
                         public juce::FileDragAndDropTarget,
                         private juce::Timer
{
public:
    /** The cached backdrop (panels, titles, labels); EditorTests checks it is reused. */
    const neon::crt::CachedPainter& getBackdrop() const noexcept { return backdrop; }

    explicit NeonSynthEditor (NeonSynthProcessor& p);
    ~NeonSynthEditor() override;

    void resized() override;

    /** Escape cancels an armed MIDI learn from any control. A key goes to the focused component
        first and then up through its parents to here, so this catches it even when the host
        left focus on a knob or menu. */
    bool keyPressed (const juce::KeyPress& key) override;

    /** Step keys (StepKeys.h): a key that comes up ends its step's note. */
    bool keyStateChanged (bool isKeyDown) override;

    /** The computer keyboard's step keys, for EditorTests. */
    StepKeys& getStepKeys() noexcept   { return stepKeys; }

    void paint (juce::Graphics& g) override;

    /** How the manual is opened; the real calls by default, stubs in the tests (nothing opens there).
        The PDF goes to the system's viewer by its path (File::startAsProcess): a file:// URL made by
        juce::URL (File) loses the drive letter on Windows, so ShellExecute did nothing (v1.17.1).
        openFile returns false when nothing could open it, and the manual on GitHub opens instead. */
    std::function<bool (const juce::File&)> openFile = [] (const juce::File& file) { return file.startAsProcess(); };
    std::function<void (const juce::URL&)>  openUrl  = [] (const juce::URL& url) { url.launchInDefaultBrowser(); };
    /** The folders searched for the installed PDF, in order (tests point it at a temporary folder). */
    juce::Array<juce::File> manualFolders;
    static inline const juce::String manualOnGitHub { "https://github.com/kv244/NeonSynth/blob/master/docs/NeonSynth-User-Manual.md" };
    /** The installed NeonSynth-User-Manual-<version>.pdf, or a default File when none is in manualFolders. */
    juce::File findInstalledManual() const;
    /** What "?" does: the PDF when found and it opens (openFile), else the manual on GitHub (openUrl). */
    void openManual();

    /** The Standalone's "?" menu (v1.18.2); a plug-in's "?" opens the manual directly. */
    enum HelpMenuItem { helpOpenManual = 1, helpCheckAtStart, helpCheckNow,
                        helpRecord, helpRecordingsFolder,   // v1.18.2 Record what you play (appended: 1-3 keep their values)
                        helpVisualizer };                   // v1.18.4
    juce::PopupMenu createHelpMenu() const;
    void helpMenuItemChosen (int item);
    /** The update notice: only in the Standalone, nullptr in a plug-in. */
    UpdateNotice* getUpdateNotice() const noexcept   { return updateNotice.get(); }
    /** v1.18.2 Record what you play: only in the Standalone, nullptr in a plug-in. */
    RecordControls* getRecordControls() const noexcept   { return recordControls.get(); }
    /** v1.18.4 The 3D view in a window of its own: only in the Standalone, nullptr in a plug-in. */
    Visualizer* getVisualizer() const noexcept   { return visualizer.get(); }
    /** v1.18.4: only in the Standalone, nullptr in a plug-in. */
    Lattice* getLattice() const noexcept   { return lattice.get(); }
    CodePanel& getCodePanel() noexcept               { return codePanel; }   // v1.18.0, for the tests

    // v1.18.2 SLOW: view settings saved in the state like [CODE] (not parameters, not in presets).
    static inline const juce::Identifier slowViewPropertyId { "slowView" };   // bool, default off
    static inline const juce::Identifier slowRatePropertyId { "slowRate" };   // 1..20 Hz, default 4

private:
    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment   = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    static constexpr int baseWidth  = 1280;
    static constexpr int baseHeight = 860;
    static constexpr int timerHz    = 30;
    // How a control that does nothing at the moment is drawn: dimmed, still readable. Shared by
    // the constructor and updateRingControls() since the v1.17.1 split.
    static constexpr float unusedAlpha = 0.45f;   // a source's controls while another source plays
    static_assert (PageBar::dimmedAlpha == unusedAlpha, "a dimmed page tab looks like a dimmed control");
    static inline const juce::Identifier viewPropertyId { "view" };
    static inline const juce::Identifier codePanelPropertyId { "codePanel" };   // v1.18.0: [CODE], a view setting
    static inline const juce::Identifier drawPropertyId { "draw" };   // DRAW in the SHAPE strip
    static inline const juce::Identifier sourceTabPropertyId { "sourceTab" };  // 0 = the source's own knobs, 1 = RING
    static inline const juce::Identifier pagePropertyId { "page" };            // 0 = PLAY, 1 = FEEDBACK; 2 = FX

    float scale() const noexcept { return (float) getWidth() / (float) baseWidth; }

    /** 100% if the window (and a title bar's worth) fits the main screen's usable area, otherwise 75%. */
    static float openingScale();

    // The knob row of the sample strip: Sample's five knobs, Granular's seven (sharing ROOT),
    // or the five sculpting knobs while Oscillator or Random plays; or (the RING tab)
    // the ring modulator's and FM's five controls, whatever the source. A slot holds a knob, or
    // TRACK's switch.
    struct KnobSlot { juce::Component* knob; juce::Label* readout; const char* name; };
    enum class StripMode { sample, granular, shape };

    std::vector<KnobSlot> knobRow() { return sourceTab == 1 ? ringRow() : knobRowFor (stripMode); }
    std::vector<KnobSlot> knobRowFor (StripMode mode);
    std::vector<KnobSlot> ringRow();
    std::vector<KnobSlot> allKnobSlots();

    /** The knob row spans the SOURCE panel's inner width (x = 32 to 400), shared out evenly. */
    static juce::Range<int> rowKnobSpan (int i, int count) noexcept;

    void layoutKnobRow();

    /** Puts every control in its place on the 1280 x 860 grid (the knob row is placed by layoutKnobRow()). */
    void layout();

    // The right-hand column (964, 82, 300 x 548): OUTPUT on top, the page's (PLAY: MODULATION) below.
    static inline const juce::Rectangle<int> outputPanel { 964, 82, 300, 266 };
    static constexpr int outputStripTop = 228;   // GAIN's label; the fader and meter below it, under CHARACTER's MIX

    /** The CRT frame, the panels and the static labels, drawn on the design grid (under the
        controls) and cached in `backdrop`; how each piece looks lives in CrtFrame.h. */
    void paintContent (juce::Graphics& g);

    /** name + details, with the name shortened ("...") so the details always fit the label. */
    juce::String fitSampleName (const juce::String& name, const juce::String& details) const;

    /** 48000 -> "48 kHz", 44100 -> "44.1 kHz", 22050 -> "22.05 kHz". */
    static juce::String formatSampleRate (double rate);

    //==========================================================================
    // Sample files

    static bool isSampleFile (const juce::String& path);
    void chooseSampleFile();

public:
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int, int) override;

private:
    void setUpLinearSlider (juce::Slider& slider, juce::Colour colour);
    void setUpReadout (juce::Label& label, juce::Colour colour, juce::Justification justification);

    /** SCANLINES: the overlay on or off, saved with the session (not a parameter). */
    void setScanlines (bool on);
    void setView (int view);

    /** Shows page 0 (PLAY) or 1 (FEEDBACK) in the middle row, kept with the session (not a parameter). */
    void setPage (int page);

    /** 0: the source's own knob row (SHAPE, SAMPLE or GRAINS), 1: RING's, in the same place. */
    void setSourceTab (int tab);

    /** HZ dimmed while TRACK is on, RATIO while it is off, INDEX for Sample and Granular (D4). */
    void updateRingControls();

    /** The Voices parameter: how many voices may play (16 if this build has no such parameter). */
    int voiceCount() const;

    void updateReadouts();
    void timerCallback() override;

    /** Everything the editor shows lives here, at the design size; resized() scales it to the window. */
    struct Content : juce::Component
    {
        std::function<void (juce::Graphics&)> onPaint;
        void paint (juce::Graphics& g) override { if (onPaint) onPaint (g); }
    };

    NeonSynthProcessor&           synthProcessor;
    juce::AudioProcessorValueTreeState& apvts;
    CrtLookAndFeel crtLook;   // declared before content, so it outlives everything that uses it
    Content content;   // declared before every control, so it outlives them
    neon::crt::CachedPainter backdrop;   // paintContent(), drawn once per change

    std::atomic<float>* cutoffValue = nullptr;
    std::atomic<float>* filterValue = nullptr;
    std::atomic<float>* gainValue = nullptr;
    std::atomic<float>* widthValue = nullptr;
    std::atomic<float>* characterMixValue = nullptr;
    std::atomic<float>* seqTempoValue = nullptr;
    std::atomic<float>* seqSwingValue = nullptr;
    std::atomic<float>* seqGateValue = nullptr;
    std::atomic<float>* smpRootValue = nullptr;
    std::atomic<float>* smpStartValue = nullptr;
    std::atomic<float>* smpLoopStartValue = nullptr;
    std::atomic<float>* smpLoopEndValue = nullptr;
    std::atomic<float>* smpXfadeValue = nullptr;
    std::atomic<float>* grPosValue = nullptr;
    std::atomic<float>* grScanValue = nullptr;
    std::atomic<float>* grScanSyncValue = nullptr;   // v1.16.5: SCAN SYNC and FREEZE change SCAN's readout
    std::atomic<float>* grFreezeValue = nullptr;
    std::atomic<float>* grSizeValue = nullptr;
    std::atomic<float>* grDensityValue = nullptr;
    std::atomic<float>* grSprayValue = nullptr;
    std::atomic<float>* grJitterValue = nullptr;
    std::atomic<float>* chopOvertoneValue = nullptr;
    std::atomic<float>* chopCombValue = nullptr;
    std::atomic<float>* noiseValue = nullptr;
    std::atomic<float>* foldDriveValue = nullptr;
    std::atomic<float>* foldVelValue = nullptr;   // v1.16.1: VEL -> FOLD DRIVE
    std::atomic<float>* foldMixValue = nullptr;
    std::atomic<float>* filterResValue = nullptr;
    std::atomic<float>* filterModeValue = nullptr;
    std::atomic<float>* voiceCountValue = nullptr;

    // Visualisers and their data
    SignalHistory    history;
    OscilloscopeView oscilloscope;
    SpectrumView     spectrum;
    LevelMeter       meter;
    VoiceLeds        voiceLeds;
    std::array<float, NeonSynthProcessor::scopeFifoSize> scratchLeft {}, scratchRight {}, scratchMid {};

    juce::TextButton scopeButton { "SCOPE" }, spectrumButton { "SPECTRUM" }, harmonicsButton { "HARMONICS" };
    HarmonicsView    harmonicsView;   // the third view
    juce::TooltipWindow tooltipWindow { &content };   // in the content, so it has the CRT look and the window's zoom

    // Controls
    juce::ComboBox waveformCombo;
    juce::Slider   gainSlider, widthSlider;
    juce::Label voiceCountReadout;   // "16 V" or "MONO", beside the lights
    juce::Label gainReadout, widthReadout;

    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveformAttachment;
    std::unique_ptr<SliderAttachment> gainAttachment, widthAttachment;

    // CHARACTER (the Volterra stage) and its MIX, in the OUTPUT panel under WIDTH
    juce::ComboBox   characterCombo;
    juce::Slider     characterMixSlider;
    juce::Label      characterMixReadout;
    std::unique_ptr<ComboBoxAttachment> characterAttachment;
    std::unique_ptr<SliderAttachment>   characterMixAttachment;

    // Source and sample
    juce::ComboBox sourceCombo, smpLoopCombo;
    std::unique_ptr<ComboBoxAttachment> sourceAttachment, smpLoopAttachment;
    SampleView       sampleView;
    juce::Label      sampleNameLabel, sampleStatusLabel;
    juce::TextButton loadButton { "LOAD" }, padButton { "PAD" };
    juce::Slider     smpRootKnob, smpStartKnob, smpLoopStartKnob, smpLoopEndKnob, smpXfadeKnob;
    juce::Label      smpRootReadout, smpStartReadout, smpLoopStartReadout, smpLoopEndReadout, smpXfadeReadout;
    std::array<std::unique_ptr<SliderAttachment>, 5> sampleKnobAttachments;
    juce::Slider     grPosKnob, grScanKnob, grSizeKnob, grDensityKnob, grSprayKnob, grJitterKnob;
    juce::Label      grPosReadout, grScanReadout, grSizeReadout, grDensityReadout, grSprayReadout, grJitterReadout;
    std::array<std::unique_ptr<SliderAttachment>, 6> grainKnobAttachments;
    ShapeView        shapeView;
    juce::Slider     chopOvertoneKnob, chopCombKnob, noiseKnob, foldDriveKnob, foldMixKnob, foldVelKnob;
    juce::Label      chopOvertoneReadout, chopCombReadout, noiseReadout, foldDriveReadout, foldMixReadout, foldVelReadout;
    std::array<std::unique_ptr<SliderAttachment>, 6> shapeKnobAttachments;
    StripMode stripMode = StripMode::shape;   // what the sample strip shows (follows Source)

    // The ring modulator and FM, on the RING tab of the SOURCE panel's title row.
    juce::TextButton sourceTabButton { "SHAPE" }, ringTabButton { "RING" };   // the first is named after the strip
    juce::Slider     ringRatioKnob, ringHzKnob, ringMixKnob, fmIndexKnob, fmVelKnob;
    juce::TextButton ringTrackButton { "TRACK" };
    juce::Label      ringRatioReadout, ringHzReadout, ringTrackReadout, ringMixReadout, fmIndexReadout, fmVelReadout;
    std::array<std::unique_ptr<SliderAttachment>, 5> ringKnobAttachments;
    std::unique_ptr<ButtonAttachment> ringTrackAttachment;
    std::unique_ptr<juce::ParameterAttachment> ringTrackListener;
    std::atomic<float>* ringRatioValue = nullptr;
    std::atomic<float>* ringHzValue = nullptr;
    std::atomic<float>* ringTrackValue = nullptr;
    std::atomic<float>* ringMixValue = nullptr;
    std::atomic<float>* fmIndexValue = nullptr;
    std::atomic<float>* fmVelValue = nullptr;     // v1.16.1: VEL -> FM INDEX
    int sourceTab = 0;   // see setSourceTab()
    bool fmIndexUsable = true;   // the source plays through the oscillators (Oscillator, Random): FM reaches it
    bool ringTrackOn = true;     // TRACK, as its listener last reported it
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String fittedFor;      // the sample label's last unshortened text, and the width it was fitted to
    int fittedWidth = -1;

    // Step sequencer
    StepGrid           stepGrid;
    juce::TextButton seqOnButton { "RUN" }, seqSyncButton { "SYNC" };
    juce::Slider       seqTempoSlider, seqSwingSlider, seqGateSlider;
    juce::ComboBox     seqRateCombo, seqModeCombo;
    juce::Label        seqTempoReadout, seqSwingReadout, seqGateReadout;
    std::unique_ptr<ButtonAttachment>   seqOnAttachment, seqSyncAttachment;
    std::unique_ptr<SliderAttachment>   seqTempoAttachment, seqSwingAttachment, seqGateAttachment;
    std::unique_ptr<ComboBoxAttachment> seqRateAttachment, seqModeAttachment;
    // The pattern row (after stepGrid, which it hooks into)
    PatternRow         patternRow { synthProcessor, stepGrid };
    StepKeys           stepKeys { synthProcessor };   // Q-I and A-K play steps 1-16 while held
    void updateStepKeys();   // timer: releases keys that went up unseen, lights the held steps

    // v1.16.2: CHORD in the pattern row, the chord (or MIDI learn's status) under the lights, and
    // MIDI learn's right-click menu and marks over every control.
    ChordBox           chordBox { apvts };
    ChordStepsButton   chordStepsButton { apvts };   // v1.17.0: CHORD on the steps too
    ArpControls        arpControls { apvts };        // v1.18.3: ARP and ARP OCT, left of CHORD
    ChordReadout       chordReadout { synthProcessor, voiceLeds };
    ScaleFinder        scaleFinder { synthProcessor };   // v1.18.2: FIND, right of UNDO
    MidiLearnOverlay   midiLearnOverlay { synthProcessor, content };

    // The header's preset bar (PresetBar.h) and HOLD
    PresetBar        presetBar { synthProcessor.getPresetManager() };
    AbCompare        abCompare { synthProcessor.getAbSnapshots() };   // v1.18.2: [A] [B] [A>B]
    juce::TextButton holdButton { "HOLD" };
    std::unique_ptr<ButtonAttachment> holdAttachment;

    // v1.12.0 "Fourier": above the SHAPE strip while Oscillator or Random plays.
    juce::TextButton customButton { "CUSTOM" }, naiveButton { "NAIVE" }, drawButton { "DRAW" };
    std::unique_ptr<ButtonAttachment> customAttachment, naiveAttachment;
    void setDrawMode (bool on);
    // What the SPECTRUM's aliasing marks follow (see aliasSourceNow()).
    std::atomic<float>* naiveValue = nullptr;
    std::atomic<float>* customValue = nullptr;
    std::atomic<float>* harmonicsValue = nullptr;
    std::atomic<float>* waveformValue = nullptr;
    std::atomic<float>* sourceValue = nullptr;
    SpectrumView::AliasSource aliasSourceNow (float lowestHz) const;
    /** The carrier's frequency for the SPECTRUM's mark (RATIO x the lowest note, or HZ); 0 with both stages off. */
    float carrierHzNow (float lowestHz) const;

    // "?": opens the user manual (openManual)
    juce::TextButton helpButton { "?" };
    std::unique_ptr<UpdateNotice> updateNotice;   // v1.18.2, Standalone only
    std::unique_ptr<RecordControls> recordControls;   // v1.18.2, Standalone only: the strip over the logo and the Save dialog
    std::unique_ptr<Visualizer> visualizer;   // v1.18.4, Standalone only: fed by the timer, so it goes with the editor
    std::unique_ptr<Lattice> lattice;   // v1.18.4, Standalone only
    juce::TextButton scanlinesButton { "SCANLINES" };
    neon::crt::ScanlineOverlay scanlines;

    // v1.18.0: the live code panel over the bottom of the view's display, and [CODE] in the
    // view's tab row, which switches it (saved with the session, not a parameter).
    CodePanel        codePanel { synthProcessor, &synthProcessor.getMidiLearn() };
    juce::TextButton codeButton { "CODE" };
    void setCodePanel (bool on);

    // v1.18.2 SLOW (SlowScope, a child of the scope). The HEARD tap has one reader: the timer reads
    // it once into heardFrame and hands the frame to the SHAPE strip, to SLOW and to the visualizer.
    HeardCycle::Frame heardFrame;
    void setSlowView (bool on);
    /** SLOW's wish for the tap and the code panel's bottom: both follow SLOW on and the SCOPE view shown. */
    void updateSlowView();

    // The pages and their tabs. Adding a page: its class, a slot here and a tab below.
    static constexpr int numPages = 4;
    static constexpr int grainPageIndex = 3;   // GRAIN, Ctrl+4: its tab dims while the source is not Granular
    std::array<std::unique_ptr<Page>, numPages> pages;
    std::array<bool, numPages> pageLaidOut {};
    int shownPage = 0;
    PageBar pageBar { { "PLAY", "The play page: ENVELOPE, FILTER and MODULATION", 50 },
                      { "FEEDBACK", "The feedback page: the voice feeds its own filtered output back", 78 },
                      { "FX", "The effects page: chorus, echo and reverb on the summed voices", 42 },
                      { "GRAIN", "Show the grain cloud: its size and pan spread, FREEZE and SCAN SYNC", 58 } };

    std::unique_ptr<juce::ParameterAttachment> sourceListener;   // last: destroyed first

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NeonSynthEditor)
};
