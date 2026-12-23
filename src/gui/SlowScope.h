// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include "gui/SlowScopeModel.h"
#include "gui/CrtTheme.h"

/**
    v1.18.2 SLOW, the scope's slow motion (layout-spec.md part 2; mock-ups slow-scope.png and
    slow-paused-step.png). A child of OscilloscopeView covering it, at the scope's size.

    Off, it is transparent and only its [SLOW] button shows, in the scope's bottom-right corner
    (872, 300, 52, 22 on the design grid). On, it paints the scope's backdrop itself and draws the
    cycle really heard (the HEARD tap: one cycle of the lowest Oscillator or Random voice, after the
    FILTER), traced by a beam RATE times a second, the previous sweep a faint "before" under it; a
    bar along the bottom holds PAUSE, STEP, PIN and RATE (1-20 Hz). SlowScopeModel decides what is
    shown; this only draws it.

    It does not read the processor: the editor reads the tap once a tick and hands the frame to
    update() (and to the SHAPE strip). The children carry no component IDs (as abCompare's), so the
    editor-wide layout tests see only "scopeView"; the tests reach them through the getters.
    Nothing here touches the audio. Message thread only.
*/
class SlowScope : public juce::Component,
                  public juce::SettableTooltipClient
{
public:
    SlowScope();

    /** SLOW on or off (the editor saves it as the view setting "slowView"). */
    void setSlow (bool on, juce::NotificationType notification = juce::sendNotification);
    bool isSlow() const noexcept   { return slowOn; }

    /** RATE, sweeps a second (1-20; saved as "slowRate"). */
    void setRate (int hz, juce::NotificationType notification = juce::sendNotification);
    int getRate() const noexcept   { return model.getRate(); }

    /** Called when the user turns SLOW on or off, and when RATE moves. */
    std::function<void (bool)> onSlowChanged;
    std::function<void (int)> onRateChanged;

    /** One editor tick: the frame read this tick (nullptr if none came), the note shown in the
        corner (0: none), whether the source has a single cycle (Oscillator, Random), and the clock. */
    void update (const HeardCycle::Frame* heard, float noteHz, bool cycleSource, double nowMs);

    void paint (juce::Graphics& g) override;
    void resized() override;

    // Captions and centre texts (the view's description is the caption).
    static constexpr char runningCaption[] = "SLOW: one cycle of the lowest voice, after the FILTER";
    static constexpr char pausedCaption[]  = "SLOW paused: STEP shows the next cycle played";
    static constexpr char noCycleCaption[] = "SLOW: Sample and Granular have no single cycle";
    static constexpr char noNoteText[]     = "play a note: SLOW draws its cycle";
    static constexpr char noCycleText[]    = "SLOW follows the Oscillator and Random sources";

    /** What is drawn now, for the tests. */
    enum class Shown { off, running, paused, noNote, noCycleSource };
    Shown getShown() const noexcept;
    juce::String getCaption() const;

    // Parts, for the tests and the editor.
    juce::TextButton& getSlowButton() noexcept    { return slowButton; }
    juce::TextButton& getPauseButton() noexcept   { return pauseButton; }
    juce::TextButton& getStepButton() noexcept    { return stepButton; }
    juce::TextButton& getPinButton() noexcept     { return pinButton; }
    juce::Slider& getRateSlider() noexcept        { return rateSlider; }
    const SlowScopeModel& getModel() const noexcept   { return model; }

    /** The parts on the 1280 x 860 design grid (the scope sits at 444, 128). */
    struct Design
    {
        static constexpr int scopeX = 444, scopeY = 128;
        static inline const juce::Rectangle<int> slowButton { 872, 300, 52, 22 }, bar { 452, 298, 476, 26 },
            pause { 456, 300, 64, 22 }, step { 524, 300, 60, 22 }, pin { 588, 300, 50, 22 },
            rateLabel { 648, 300, 38, 22 }, rate { 688, 302, 120, 18 }, readout { 812, 300, 50, 22 },
            caption { 452, 136, 476, 16 }, wave { 452, 156, 476, 138 }, traceArea { 452, 136, 476, 188 };
        static juce::Rectangle<int> local (juce::Rectangle<int> r) noexcept   { return r.translated (-scopeX, -scopeY); }
    };

private:
    void refreshControls();
    void rebuildPaths();
    juce::Path pathOf (const HeardCycle::Frame& frame) const;
    float yAt (const HeardCycle::Frame& frame, float position) const;
    void paintBar (juce::Graphics& g) const;

    SlowScopeModel model;
    bool slowOn = false, cycleSourceShown = true, noteShown = false;
    float shownNoteHz = 0.0f;
    float range = 0.25f;   // auto-range, as the scope's: the peak at 0.45 of the height, slow release
    int pathsFor = -1;     // the latch count the paths were built for
    juce::Path currentPath, ghostPath;

    juce::TextButton slowButton { "SLOW" }, pauseButton { "PAUSE" }, stepButton { "STEP" }, pinButton { "PIN" };
    juce::Slider rateSlider;
    neon::crt::CachedPainter backdrop;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SlowScope)
};
