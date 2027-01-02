// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <vector>
#include "gui/VisualizerScene.h"

/**
    Where a VisualizerScene is drawn (v1.18.4), on a thread of its own either way, so the synth's
    controls stay quick:

      OpenGL     JUCE's OpenGL thread, at the screen's own size
      software   if OpenGL 3.2 does not start: a background thread paints a picture of at most 720
                 lines, and paint() only stretches it over the window

    push() hands over one tick from the message thread; the drawing thread takes whatever has
    arrived, moves the scene on by it and draws once, so a slow computer drops pictures and never
    time. If it keeps falling behind, the scene gets less detail, and more again once it keeps up.

    None of this is near the audio thread: the ticks come from the editor's timer.
*/
class VisualizerCanvas final : public juce::Component,
                               public juce::SettableTooltipClient,
                               private juce::OpenGLRenderer,
                               private juce::AsyncUpdater
{
public:
    enum class Engine { openGL, software };

    VisualizerCanvas (std::unique_ptr<VisualizerScene> sceneToShow, Engine firstChoice);
    ~VisualizerCanvas() override;

    /** Call these around moving the canvas from one window to another. JUCE 9.0.7 does let go of
        OpenGL by itself, but only once the canvas is in its new window; on Linux the old window then
        keeps a pointer to the freed context and crashes when it is next shown. */
    void leaveWindow();
    void enterWindow();

    /** One tick of the editor's timer. */
    void push (const VisualizerInput& input);

    Engine getEngine() const noexcept         { return engine; }
    /** Why OpenGL was given up, or an empty string. */
    juce::String getOpenGLProblem() const     { return problem; }
    /** Pictures drawn so far, by either engine. */
    int getPicturesDrawn() const noexcept     { return drawn.load(); }
    /** The software engine's newest picture (null before the first), for the tests. */
    juce::Image getSoftwarePicture() const;

    std::function<void()> onDoubleClick, onMouseMove;

    /** The software picture's size for a window of w by h real pixels: the same shape, at most 720 lines. */
    static juce::Point<int> softwareSize (int w, int h) noexcept;

    /** Lowers the detail when pictures come late, and raises it again. Drawing thread only. */
    class Pace
    {
    public:
        /** After a picture that covered `ticks` ticks; returns the detail to draw with. */
        int next (int ticks) noexcept;
        int detail() const noexcept   { return level; }

    private:
        static constexpr int window = 30, tooMany = 10, calmWindows = 10;   // a second's pictures; a third late; 10 s calm
        int level = VisualizerScene::maxDetail, ceiling = VisualizerScene::maxDetail;
        int pictures = 0, late = 0, calm = 0;
        bool raised = false;
    };

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;

private:
    class Painter;

    void newOpenGLContextCreated() override;
    void renderOpenGL() override;
    void openGLContextClosing() override;
    void handleAsyncUpdate() override;

    /** Drawing thread: moves the scene on by the ticks that arrived. False if none did. */
    bool catchUp();
    void useSoftware (const juce::String& why);

    static constexpr int waitingLimit = 48;     // the landscape's depth: older ticks would not be seen
    static constexpr int startLimit = 60;       // ticks in a window without a picture before OpenGL is given up (2 s)

    std::unique_ptr<VisualizerScene> scene;
    Pace pace;                                  // the drawing thread's, like the scene

    std::mutex waitingLock;
    std::vector<VisualizerInput> waiting;       // under waitingLock
    std::vector<VisualizerInput> taken;         // the drawing thread's

    Engine engine;
    juce::String problem;
    int ticksWaited = 0, drawnElsewhere = 0;    // since the canvas came into this window, and before
    std::atomic<int> drawn { 0 };

    std::mutex problemLock;
    juce::String glProblem;                     // under problemLock, set by OpenGL's thread
    std::atomic<bool> glUsable { false };

    std::unique_ptr<Painter> painter;           // software only
    juce::OpenGLContext context;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VisualizerCanvas)
};
