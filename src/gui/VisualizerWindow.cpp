// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/VisualizerWindow.h"

namespace
{
    const juce::String placePrefix { "window:" };
    const juce::String hint { "The last 1.6 seconds of the wave: left to right is one cycle, front to back is time. "
                              "Double-click or press F11 to fill the screen, Esc to come back" };
}

/** The borderless window that fills a screen; its keys go to the visualizer's window. */
class VisualizerWindow::ScreenFiller final : public juce::Component
{
public:
    ScreenFiller (VisualizerWindow& o, juce::Rectangle<int> screen) : owner (o)
    {
        setName (o.getName());
        setTitle (o.getName());
        setOpaque (true);
        setWantsKeyboardFocus (true);
        setBounds (screen);
        addAndMakeVisible (owner.canvas);
        owner.canvas.setBounds (getLocalBounds());
        addToDesktop (juce::ComponentPeer::windowAppearsOnTaskbar);
        setBounds (screen);   // again: some systems keep a new window clear of the task bar
        setVisible (true);
    }

    void paint (juce::Graphics& g) override                  { g.fillAll (juce::Colours::black); }
    void resized() override                                  { owner.canvas.setBounds (getLocalBounds()); }
    bool keyPressed (const juce::KeyPress& key) override     { return owner.keyPressed (key); }
    void userTriedToCloseWindow() override                   { owner.closeButtonPressed(); }

private:
    VisualizerWindow& owner;
};

/** The hint window for the canvas alone: the editor has its own for its controls. */
struct VisualizerWindow::CanvasTooltip final : public juce::TooltipWindow
{
    explicit CanvasTooltip (VisualizerWindow& o) : owner (o) {}

    juce::String getTipFor (juce::Component& c) override
    {
        return &c == &owner.canvas && ! owner.isFullScreenMode() ? juce::TooltipWindow::getTipFor (c) : juce::String();
    }

    VisualizerWindow& owner;
};

//==============================================================================
VisualizerWindow::VisualizerWindow (std::unique_ptr<VisualizerScene> scene, VisualizerCanvas::Engine engine,
                                    juce::LookAndFeel& tooltipLook, const juce::File& settingsFolder)
    : juce::DocumentWindow ("NeonSynth Visualizer", juce::Colours::black, juce::DocumentWindow::allButtons),
      file (settingsFolder != juce::File() ? settingsFolder.getChildFile (fileName) : juce::File()),
      canvas (std::move (scene), engine), tooltip (std::make_unique<CanvasTooltip> (*this))
{
    canvas.setTooltip (hint);
    canvas.onDoubleClick = [this] { toggleLater(); };
    canvas.onMouseMove = [this]
    {
        ticksStill = 0;
        canvas.setMouseCursor (juce::MouseCursor::NormalCursor);
    };
    tooltip->setLookAndFeel (&tooltipLook);

    setUsingNativeTitleBar (true);
    setResizable (true, false);
    setResizeLimits (minWidth, minHeight, 32768, 32768);
    setContentNonOwned (&canvas, false);
    knownScreens = usableAreas();
    setBounds (reachableBounds (file.existsAsFile() && file.getSize() < 1024 ? parseBounds (file.loadFileAsString()) : juce::Rectangle<int>(), knownScreens));
    setVisible (true);
}

VisualizerWindow::~VisualizerWindow()
{
    cancelPendingUpdate();
    if (isFullScreenMode())
        setFullScreenMode (false);
    savePlace();
    tooltip->setLookAndFeel (nullptr);
    canvas.leaveWindow();
    clearContentComponent();
}

void VisualizerWindow::tick (const VisualizerInput& input)
{
    canvas.push (input);

    if (isFullScreenMode() && ++ticksStill == 60)   // two seconds: the pointer is in the way of the picture
        canvas.setMouseCursor (juce::MouseCursor::NoCursor);

    if (++ticks % 30 == 0)
        if (auto now = usableAreas(); now != knownScreens)
        {
            knownScreens = std::move (now);
            screensChanged();
        }
}

juce::Array<juce::Rectangle<int>> VisualizerWindow::usableAreas()
{
    juce::Array<juce::Rectangle<int>> areas;
    for (const auto& display : juce::Desktop::getInstance().getDisplays().displays)
        areas.insert (display.isMain ? 0 : -1, display.userBounds.toNearestInt());
    return areas;
}

void VisualizerWindow::screensChanged()
{
    if (isFullScreenMode())
    {
        // Still a screen there, perhaps at another size: fill it. Gone: back to a window.
        const auto middle = screenFiller->getBounds().getCentre().toFloat();
        for (const auto& display : juce::Desktop::getInstance().getDisplays().displays)
            if (display.logicalBounds.contains (middle))
            {
                screenFiller->setBounds (display.logicalBounds.getSmallestIntegerContainer());
                return;
            }
        setFullScreenMode (false);
    }
    if (const auto reachable = reachableBounds (getBounds(), knownScreens); reachable != getBounds())
        setBounds (reachable);
}

void VisualizerWindow::setFullScreenMode (bool shouldFill)
{
    if (shouldFill == isFullScreenMode())
        return;

    if (shouldFill)
    {
        const auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getBounds());
        if (display == nullptr)
            return;
        canvas.leaveWindow();
        clearContentComponent();
        screenFiller = std::make_unique<ScreenFiller> (*this, display->logicalBounds.getSmallestIntegerContainer());
        setVisible (false);
        ticksStill = 0;
        juce::Desktop::setScreenSaverEnabled (false);   // a class may watch for minutes with no key pressed
    }
    else
    {
        juce::Desktop::setScreenSaverEnabled (true);
        canvas.setMouseCursor (juce::MouseCursor::NormalCursor);
        canvas.leaveWindow();
        setContentNonOwned (&canvas, false);   // takes it out of the screen filler
        setVisible (true);
        screenFiller.reset();
    }
    canvas.enterWindow();
    bringToFront();
}

juce::Component& VisualizerWindow::getShownWindow() noexcept
{
    if (screenFiller != nullptr)
        return *screenFiller;
    return *this;
}

void VisualizerWindow::bringToFront()
{
    if (! isFullScreenMode() && isMinimised())
        setMinimised (false);
    getShownWindow().toFront (true);
}

void VisualizerWindow::toggleLater()
{
    triggerAsyncUpdate();   // the canvas is moved to another window: not inside its own mouse or key event
}

void VisualizerWindow::handleAsyncUpdate()
{
    setFullScreenMode (! isFullScreenMode());
}

bool VisualizerWindow::keyPressed (const juce::KeyPress& key)
{
    if (key == juce::KeyPress::F11Key || (key == juce::KeyPress::escapeKey && isFullScreenMode()))
    {
        toggleLater();
        return true;
    }
    return juce::DocumentWindow::keyPressed (key);
}

void VisualizerWindow::closeButtonPressed()
{
    if (onClose)
        onClose();
}

//==============================================================================
juce::Rectangle<int> VisualizerWindow::parseBounds (const juce::String& text)
{
    for (const auto& line : juce::StringArray::fromLines (text))
    {
        if (! line.startsWith (placePrefix))
            continue;
        const auto numbers = juce::StringArray::fromTokens (line.fromFirstOccurrenceOf (placePrefix, false, false).trim(), " ", {});
        if (numbers.size() != 4)
            return {};
        std::array<int, 4> n {};
        for (int i = 0; i < 4; ++i)
        {
            if (! numbers[i].containsOnly ("-0123456789") || numbers[i].length() > 6)
                return {};
            n[(size_t) i] = numbers[i].getIntValue();
        }
        return n[2] > 0 && n[3] > 0 ? juce::Rectangle<int> (n[0], n[1], n[2], n[3]) : juce::Rectangle<int>();
    }
    return {};
}

juce::Rectangle<int> VisualizerWindow::reachableBounds (juce::Rectangle<int> saved, const juce::Array<juce::Rectangle<int>>& screens)
{
    constexpr int titleBar = 30, enoughWidth = 80, enoughHeight = 15;   // of the title bar, to grab it by
    const auto handle = saved.withHeight (titleBar).translated (0, -titleBar);   // the system's title bar lies above the bounds
    if (! saved.isEmpty())
        for (const auto& screen : screens)
            if (const auto seen = handle.getIntersection (screen); seen.getWidth() >= enoughWidth && seen.getHeight() >= enoughHeight)
                return saved.withSize (juce::jmax (minWidth, saved.getWidth()), juce::jmax (minHeight, saved.getHeight()));

    const auto size = saved.isEmpty() ? juce::Rectangle<int> (960, 540) : saved;
    if (screens.isEmpty())
        return size.withPosition (0, titleBar);
    const auto room = screens.getFirst().withTrimmedTop (titleBar).reduced (20);
    return room.withSizeKeepingCentre (juce::jlimit (minWidth, juce::jmax (minWidth, room.getWidth()), size.getWidth()),
                                       juce::jlimit (minHeight, juce::jmax (minHeight, room.getHeight()), size.getHeight()));
}

void VisualizerWindow::savePlace()
{
    if (file == juce::File() || isFullScreen() || isMinimised())
        return;   // maximised or minimised: the place it had before is the one to keep
    const auto b = getBounds();
    if (file.getParentDirectory().createDirectory())
        file.replaceWithText (placePrefix + " " + juce::String (b.getX()) + " " + juce::String (b.getY()) + " "
                                  + juce::String (b.getWidth()) + " " + juce::String (b.getHeight()) + "\n", false, false, "\n");
}
