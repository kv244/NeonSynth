// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <functional>
#include <memory>
#include "gui/VisualizerCanvas.h"

/**
    The visualizer's window (v1.18.4): an ordinary window that can be dragged to a second screen
    or a projector. F11 or a double-click fills the screen it is on; F11, a double-click or Esc
    brings the window back.

    Full screen is a second, borderless window the size of the screen, and the canvas moves into
    it. It is not JUCE's kiosk mode, because on Windows that ends as soon as another program is
    clicked, and a teacher clicks their slides while the class watches the wave.

    Where the window was is kept in Documents/NeonSynth/Visualizer.txt ("window: x y w h").
    Unplugging its screen brings it to the main one.
*/
class VisualizerWindow final : public juce::DocumentWindow,
                               private juce::AsyncUpdater
{
public:
    VisualizerWindow (std::unique_ptr<VisualizerScene> scene, VisualizerCanvas::Engine engine,
                      juce::LookAndFeel& tooltipLook, const juce::File& settingsFolder);
    ~VisualizerWindow() override;

    /** One tick of the editor's timer: hands the input to the canvas and watches the screens. */
    void tick (const VisualizerInput& input);

    /** Changes at once; keys and double-clicks go through the message queue first. */
    void setFullScreenMode (bool shouldFill);
    bool isFullScreenMode() const noexcept   { return screenFiller != nullptr; }

    /** Brings whichever of the two windows is showing to the front. */
    void bringToFront();

    VisualizerCanvas& getCanvas() noexcept   { return canvas; }
    /** The window on the desktop now: this one, or the one that fills the screen. */
    juce::Component& getShownWindow() noexcept;

    /** The close button (or Alt+F4) was used, on either window. Called in the window's own event: delete it later. */
    std::function<void()> onClose;

    void closeButtonPressed() override;
    bool keyPressed (const juce::KeyPress& key) override;

    static constexpr const char* fileName = "Visualizer.txt";
    static constexpr int minWidth = 320, minHeight = 180;

    /** Where to open: `saved` if its title bar can be reached on one of the screens' usable areas,
        else its size (if any) centred on the first, the main screen. */
    static juce::Rectangle<int> reachableBounds (juce::Rectangle<int> saved, const juce::Array<juce::Rectangle<int>>& screens);

    /** "window: x y w h" from the file's text; empty for anything else. */
    static juce::Rectangle<int> parseBounds (const juce::String& text);

private:
    class ScreenFiller;
    struct CanvasTooltip;

    static juce::Array<juce::Rectangle<int>> usableAreas();   // the main screen first
    void savePlace();
    void screensChanged();
    void toggleLater();
    void handleAsyncUpdate() override;

    juce::File file;
    VisualizerCanvas canvas;
    std::unique_ptr<ScreenFiller> screenFiller;   // only while the screen is filled
    std::unique_ptr<CanvasTooltip> tooltip;
    juce::Array<juce::Rectangle<int>> knownScreens;
    int ticks = 0, ticksStill = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VisualizerWindow)
};
