// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/VisualizerCanvas.h"

/** Draws the scene in software on a thread of its own; the window only shows the finished picture. */
class VisualizerCanvas::Painter final : private juce::Thread
{
public:
    explicit Painter (VisualizerCanvas& c) : juce::Thread ("Visualizer painter"), canvas (c)
    {
        startThread();
    }

    ~Painter() override
    {
        signalThreadShouldExit();
        wake.signal();
        stopThread (4000);
    }

    void request()   { wake.signal(); }

    void setSize (juce::Point<int> s) noexcept
    {
        width = s.x;
        height = s.y;
    }

    juce::Image latest() const
    {
        const std::scoped_lock lock (pictureLock);
        return picture;
    }

private:
    void run() override
    {
        while (true)
        {
            wake.wait (-1);
            if (threadShouldExit())
                return;
            const int w = width, h = height;
            if (! canvas.catchUp() || w <= 0 || h <= 0)
                continue;

            // A new picture each time: the window may still be showing the last one.
            juce::Image next (juce::Image::RGB, w, h, false, juce::SoftwareImageType());
            {
                juce::Graphics g (next);
                canvas.scene->drawSoftware (g, w, h);
            }
            {
                const std::scoped_lock lock (pictureLock);
                picture = next;
            }
            ++canvas.drawn;
            canvas.triggerAsyncUpdate();
        }
    }

    VisualizerCanvas& canvas;
    juce::WaitableEvent wake;
    std::atomic<int> width { 0 }, height { 0 };
    mutable std::mutex pictureLock;
    juce::Image picture;   // under pictureLock
};

//==============================================================================
VisualizerCanvas::VisualizerCanvas (std::unique_ptr<VisualizerScene> sceneToShow, Engine firstChoice)
    : scene (std::move (sceneToShow)), engine (firstChoice)
{
    setOpaque (true);
    setTitle ("Visualizer");
    waiting.reserve ((size_t) waitingLimit);
    taken.reserve ((size_t) waitingLimit);

    if (engine == Engine::software)
    {
        painter = std::make_unique<Painter> (*this);
        return;
    }
    context.setPreferredVersion ({ 3, 2 });
    context.setRenderer (this);
    context.setComponentPaintingEnabled (false);
    context.setContinuousRepainting (false);
    enterWindow();
}

VisualizerCanvas::~VisualizerCanvas()
{
    context.detach();   // before the scene goes: OpenGL's thread uses it until here
    painter.reset();
    cancelPendingUpdate();
}

void VisualizerCanvas::leaveWindow()
{
    context.detach();
}

void VisualizerCanvas::enterWindow()
{
    ticksWaited = 0;
    drawnElsewhere = drawn;
    if (engine == Engine::openGL)
        context.attachTo (*this);
}

void VisualizerCanvas::push (const VisualizerInput& input)
{
    {
        const std::scoped_lock lock (waitingLock);
        if ((int) waiting.size() >= waitingLimit)
            waiting.erase (waiting.begin());
        waiting.push_back (input);
    }

    if (engine == Engine::openGL)
    {
        juce::String failed;
        {
            const std::scoped_lock lock (problemLock);
            failed = glProblem;
        }
        // The driver may refuse in two ways: with a reason, or by never drawing at all.
        const auto* peer = getPeer();
        if (failed.isEmpty() && drawn == drawnElsewhere && peer != nullptr && ! peer->isMinimised() && isShowing() && ++ticksWaited > startLimit)
            failed = "OpenGL did not start";
        if (failed.isEmpty())
        {
            context.triggerRepaint();
            return;
        }
        useSoftware (failed);
    }
    painter->request();
}

void VisualizerCanvas::useSoftware (const juce::String& why)
{
    context.detach();   // stops OpenGL's thread: from here the scene is the painter's
    engine = Engine::software;
    problem = why;
    painter = std::make_unique<Painter> (*this);
    resized();
    repaint();
}

bool VisualizerCanvas::catchUp()
{
    {
        const std::scoped_lock lock (waitingLock);
        std::swap (waiting, taken);
        waiting.clear();
    }
    for (const auto& input : taken)
        scene->step (input);
    if (taken.empty())
        return false;
    scene->setDetail (pace.next ((int) taken.size()));
    return true;
}

int VisualizerCanvas::Pace::next (int ticks) noexcept
{
    late += ticks > 1 ? 1 : 0;
    if (++pictures < window)
        return level;

    const bool slow = late >= tooMany;
    calm = late == 0 ? calm + 1 : 0;
    pictures = late = 0;
    if (slow && level > 0)
    {
        if (raised)
            ceiling = level - 1;   // it has tried this level twice: stay below it
        --level;
        raised = false;
        calm = 0;
    }
    else if (calm >= calmWindows && level < ceiling)
    {
        ++level;
        raised = true;
        calm = 0;
    }
    return level;
}

//==============================================================================
void VisualizerCanvas::newOpenGLContextCreated()
{
    const auto failed = scene->createGl();
    glUsable = failed.isEmpty();
    const std::scoped_lock lock (problemLock);
    glProblem = failed;
}

void VisualizerCanvas::renderOpenGL()
{
    if (! glUsable)
        return;
    using namespace juce::gl;
    catchUp();   // also drawn without a new tick: the window may have moved or changed its size
    std::array<GLint, 4> area {};
    glGetIntegerv (GL_VIEWPORT, area.data());   // JUCE has just set it to the window, in real pixels
    scene->drawGl (area[2], area[3]);
    ++drawn;
}

void VisualizerCanvas::openGLContextClosing()
{
    glUsable = false;
    scene->destroyGl();
}

//==============================================================================
juce::Point<int> VisualizerCanvas::softwareSize (int w, int h) noexcept
{
    constexpr int mostLines = 720;
    if (h <= mostLines)
        return { w, h };
    return { juce::jmax (1, juce::roundToInt ((double) w * mostLines / h)), mostLines };
}

juce::Image VisualizerCanvas::getSoftwarePicture() const
{
    return painter != nullptr ? painter->latest() : juce::Image();
}

void VisualizerCanvas::handleAsyncUpdate()
{
    repaint();
}

void VisualizerCanvas::resized()
{
    if (painter == nullptr)
        return;
    const auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds());
    const double scale = display != nullptr ? display->scale : 1.0;
    painter->setSize (softwareSize (juce::roundToInt (getWidth() * scale), juce::roundToInt (getHeight() * scale)));
}

void VisualizerCanvas::paint (juce::Graphics& g)
{
    if (const auto picture = getSoftwarePicture(); picture.isValid())
        g.drawImage (picture, getLocalBounds().toFloat());
    else
        g.fillAll (juce::Colours::black);
}

void VisualizerCanvas::mouseDoubleClick (const juce::MouseEvent&)
{
    if (onDoubleClick)
        onDoubleClick();
}

void VisualizerCanvas::mouseMove (const juce::MouseEvent&)
{
    if (onMouseMove)
        onMouseMove();
}
