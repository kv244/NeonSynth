// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include "plugin/NeonSynthProcessor.h"
#include "dsp/CycleAnalysis.h"
#include "gui/NeonStyle.h"

/**
    One cycle of the Oscillator or Random wave as it leaves the Fold stage
    shown in the sample strip's place while either source plays.

    - The wave is drawn with CHOP and Fold applied; Noise is left out, since a
      single drawn cycle of noise would mislead more than it shows.
    - CHOP's 16 x Comb steps are marked along the cycle, the chopped ones shaded
      (faintly while Overtone is 0, when chopping changes nothing).
    - Click a step to toggle it (fully chopped or open). Drag to draw depths:
      each step the pointer passes takes the pointer's height, the top fully chopped and
      the bottom open; a chopped step is shaded by its depth. Double-click goes back to
      every second step. Steps repeat with Comb, so an edit changes every copy of a step.
    - With Random, the drawing follows the 16 levels of the lowest sounding
      Random voice, which drift as Random re-rolls them; with none sounding it
      shows a fixed example set.

    It draws the ideal wave (no band-limiting): this is a picture of the shape,
    not of the exact samples. refresh() is called by the editor's 30 Hz timer
    and repaints only when something shown has changed. Message thread only.

    CUSTOM and DRAW:
    - With CUSTOM on (and the Oscillator source) the wave is CUSTOM's: its spectrum's first
      HARMONICS harmonics, scaled as the voices' tables are, then CHOP and Fold as before.
    - If a cycle has been drawn, the drawn line is shown faintly behind that wave, so the
      rounding and ripple of 32 harmonics at a sharp corner (Gibbs) can be seen.
    - With DRAW on as well, the pointer draws the cycle instead of toggling CHOP's steps: a
      drag sets the 256 drawing points under it (filling those a fast drag skipped), and on
      release the drawing is analysed into 32 harmonics and handed to the processor once.
      A double-click clears the drawing back to a sine. With DRAW or CUSTOM off, or with
      Random, clicks toggle CHOP's steps as before.
*/
class ShapeView : public juce::Component,
                  public juce::SettableTooltipClient
{
public:
    ShapeView (NeonSynthProcessor& p, juce::AudioProcessorValueTreeState& state);
    ~ShapeView() override;

    /**
        DRAW (the editor's switch, saved with the editor's view): with DRAW on and
        CUSTOM on, the pointer draws one cycle instead of toggling CHOP's steps.
    */
    void setDrawMode (bool on);

    bool isDrawMode() const noexcept   { return drawMode; }

    /** True while the pointer draws the cycle: DRAW and CUSTOM on, with the Oscillator source. */
    bool isDrawing() const noexcept;

    /** Re-reads the settings and, for Random, the sounding levels, and reads the HEARD tap itself
        (for the tests; the editor uses the overload). Message thread. */
    void refresh();

    /** v1.18.2: as refresh(), with the HEARD cycle the editor read this tick (nullptr: none came).
        The tap has one reader, so the editor reads it once and hands the frame to SHAPE and SLOW. */
    void refresh (const HeardCycle::Frame* heard);

    void paint (juce::Graphics& g) override;

    void mouseDown (const juce::MouseEvent& e) override;

    void mouseDrag (const juce::MouseEvent& e) override;

    /** A drawing is analysed and handed over once, when the drag ends. */
    void mouseUp (const juce::MouseEvent&) override;

    /** While drawing, a double-click clears the drawing back to a sine. */
    void mouseDoubleClick (const juce::MouseEvent&) override;

    static constexpr char drawCaption[] = "Draw one cycle; it plays as its first 32 harmonics";
    static constexpr char needsCustomCaption[] = "DRAW: switch CUSTOM on to draw a cycle";
    // v1.15.0 (Julian's report, 30 Nov 2026): DRAW does nothing on Random, and a chop does nothing at OVERTONE 0.
    static constexpr char randomDrawCaption[] = "DRAW is for the Oscillator with CUSTOM; here clicks chop";
    static constexpr char overtoneZeroCaption[] = "OVERTONE is 0%: turn it up to hear the chop";

    /** The caption shown on the strip, or nullptr for none (v1.12.0 DRAW's; v1.15.0 Random's and OVERTONE 0's). */
    const char* caption() const noexcept;

    /** v1.17.3: the HEARD trace and its legend are on the strip (a voice sounds, DRAW is off). */
    bool isHeardShown() const noexcept   { return heardShown; }

    /** v1.17.3: the built cycle's brightness, 1 alone and 0.35 under the HEARD trace (it ramps between). */
    float shapeTraceAlpha() const noexcept   { return shapeAlpha; }

    /** v1.17.3: the legend's words, faint trace and bright trace. */
    static constexpr char shapeLegend[] = "SHAPE";
    static constexpr char heardLegend[] = "HEARD";

    /** The editor turns the processor's HEARD tap on while the strip is shown, and off otherwise. */
    void visibilityChanged() override;

private:
    static_assert (CycleAnalysis::numPoints == FourierState::drawingPoints, "a drawing is one analysed cycle");

    static constexpr const char* chopTooltip = "The faint line is the shape you built: one cycle after CHOP and Fold. The bright line is what "
                                               "the lowest voice plays, after RING, the envelope, DRIVE and the FILTER. Click a step to chop it (or not); "
                                               "drag to draw each step's depth, the top fully chopped; double-click for every second step. "
                                               "OVERTONE sets how far the deepest steps are cut.";
    static constexpr const char* drawTooltip = "Draw one cycle; it plays as its first 32 harmonics. "
                                               "Drag across the strip to draw; double-click for a sine.";

    /** Points of CUSTOM's wave kept for drawing it; the strip is narrower than this, so the line stays smooth. */
    static constexpr int customWavePoints = 1024;

    /** A drawing point (0..255) and value (-1..1) under a position, clamped to the strip. */
    struct DrawPoint { int index = 0; float value = 0.0f; };

    DrawPoint pointAt (juce::Point<float> position) const noexcept;

    /** The cycle now playing (before CHOP and Fold) at the drawing's points, to start a drawing from. */
    CycleAnalysis::Cycle playingCycle() const noexcept;

    bool drawMode = false;
    struct Shown
    {
        bool random = false;
        int waveform = 0, comb = 1;
        float overtone = 0.0f, drive = 3.0f, foldMix = 0.0f;
        ChopSettings::Depths depths = 0;   // step k's depth 0..15 (was an on/off pattern)
        std::array<float, VoiceInfo::randomSteps> levels {};
        bool custom = false, drawing = false;
        int harmonics = HarmonicSpectrum::numHarmonics;
        int fourierVersion = -1;                   // -1: not read yet

        bool operator== (const Shown& o) const noexcept
        {
            return random == o.random && waveform == o.waveform && comb == o.comb && overtone == o.overtone
                && drive == o.drive && foldMix == o.foldMix && depths == o.depths && levels == o.levels
                && custom == o.custom && drawing == o.drawing && harmonics == o.harmonics && fourierVersion == o.fourierVersion;
        }
    };

    /** The ideal wave at a phase, with CHOP's gain and Fold applied (no band-limiting, no noise). */
    float valueAt (float phase) const noexcept;

    /** The pattern step (0..15) under x, or -1 outside the drawing. */
    int stepAt (float x) const noexcept;

    /** The depth (0..15) a drag at height y sets: the top is fully chopped, the bottom open. */
    int depthAt (float y) const noexcept;

    NeonSynthProcessor& processor;
    std::atomic<float>* sourceValue = nullptr;
    std::atomic<float>* waveformValue = nullptr;
    std::atomic<float>* overtoneValue = nullptr;
    std::atomic<float>* combValue = nullptr;
    std::atomic<float>* driveValue = nullptr;
    std::atomic<float>* foldMixValue = nullptr;
    std::atomic<float>* customValue = nullptr;
    std::atomic<float>* harmonicsValue = nullptr;

    std::array<float, VoiceInfo::randomSteps> exampleLevels {};
    Shown shown;
    bool paintChopped = true;
    int  lastStep = -1;
    juce::Point<float> downAt;      // where the press began
    bool drawingDepths = false;     // the press has moved far enough to draw depths
    bool choppedAtZeroOvertone = false;   // a step was edited while OVERTONE was 0 (until it is raised)

    // CUSTOM's spectrum and drawing as last read (when getFourierVersion() moved), the
    // wave they play as, and the drawing in progress.
    HarmonicSpectrum spectrum = HarmonicSpectrum::defaultSpectrum();
    std::optional<FourierState::Drawing> drawing;
    float scale = HarmonicSpectrum::seriesGain;
    std::array<float, customWavePoints> customWave {};
    CycleAnalysis::Cycle pending {};
    bool dragging = false;
    DrawPoint lastPoint;

    // v1.17.3: the HEARD trace (HeardCycle.h), one cycle of the lowest sounding voice at true scale.
    static constexpr double heardHoldMs = 250.0;     // hidden once no cycle has arrived for this long
    static constexpr double shapeRampMs = 200.0;     // the built cycle dims and comes back over this
    static constexpr float  shapeDimmedAlpha = 0.35f;

    /** The HEARD frame as a path across the strip, NaN bins (short periods) interpolated. */
    juce::Path heardPathOf (const HeardCycle::Frame& frame) const;

    /** Takes a new HEARD cycle if one came, and moves the trace, its afterglow and the dimming on. */
    bool refreshHeard (const HeardCycle::Frame* heard);

    /** The small plate naming the two traces, top right (below a caption if they would meet). */
    void paintLegend (juce::Graphics& g, juce::Rectangle<float> inner) const;

    HeardCycle::Frame heardFrame;
    juce::Path heardPath;
    neon::Afterglow heardGlow;
    double lastHeardMs = -1.0e9, lastRefreshMs = 0.0;
    bool heardShown = false;
    float shapeAlpha = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ShapeView)
};
