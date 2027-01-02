// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <memory>
#include "gui/SignalHistory.h"
#include "gui/VisualizerFeed.h"
#include "gui/VisualizerWindow.h"
#include "plugin/NeonSynthProcessor.h"

/**
    The visualizer (v1.18.4, Standalone only): the wave as a landscape in a window of its own, for
    a second screen or a projector. The editor makes this only in the Standalone, opens it from the
    "?" menu and ticks it from its timer with what it has just read; a plug-in never has one.

    It only looks: no parameter, nothing in the session, and the audio is the same with the window
    open or closed. While it is open the HEARD tap is wanted (HeardWish::visualizer).
    It closes with the editor, which feeds it.
*/
class Visualizer
{
public:
    Visualizer (NeonSynthProcessor& processor, juce::LookAndFeel& tooltipLook);
    ~Visualizer();

    /** Opens the window, or brings it to the front. */
    void open();
    void close();
    bool isOpen() const noexcept                  { return window != nullptr; }
    VisualizerWindow* getWindow() const noexcept  { return window.get(); }   // nullptr while closed

    /** The editor's timer. `heard` is this tick's HEARD frame or nullptr, `fromHeard` whether the source has one. */
    void tick (const HeardCycle::Frame* heard, bool fromHeard, const SignalHistory& history, double sampleRate, float lowestHz);

    /** For the tests: where the window's place is kept, and what draws first. */
    static inline juce::File settingsFolder = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("NeonSynth");
    static inline VisualizerCanvas::Engine firstEngine = VisualizerCanvas::Engine::openGL;

private:
    NeonSynthProcessor& processor;
    juce::LookAndFeel& look;
    std::unique_ptr<VisualizerFeed> feed;
    std::unique_ptr<VisualizerWindow> window;
    bool closeWanted = false;   // the close button was pressed: the next tick closes it

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Visualizer)
};
