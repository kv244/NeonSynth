// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <array>

/** What the visualizer shows each tick of the editor's timer (30 a second), made by VisualizerFeed. */
struct VisualizerInput
{
    static constexpr int points = 256;
    using Cycle = std::array<float, points>;

    Cycle cycle {};        // one cycle of the wave, -1..1
    int   noteStarts = 0;  // notes that began since the last tick
};

/**
    One picture the visualizer can show (v1.18.4). The window (VisualizerWindow, VisualizerCanvas)
    knows only this interface, so a second scene needs no change there.

    Threads: after construction a scene belongs to whichever thread draws it, OpenGL's or the
    software painter's, never both at once: the canvas stops one before it starts the other.
    So a scene needs no locks, and must not touch components.
*/
class VisualizerScene
{
public:
    virtual ~VisualizerScene() = default;

    /** How much decoration to draw: maxDetail is all of it, 0 only what carries the data. */
    static constexpr int maxDetail = 3;
    virtual void setDetail (int detail) = 0;

    /** Moves the scene on by one tick. */
    virtual void step (const VisualizerInput& input) = 0;

    /** The whole picture, w by h pixels, with JUCE's own drawing. */
    virtual void drawSoftware (juce::Graphics& g, int w, int h) = 0;

    /** With an OpenGL context active: makes what drawGl needs. Returns why it could not, or an empty string. */
    virtual juce::String createGl() = 0;
    /** The whole picture into the framebuffer that is bound, w by h pixels. */
    virtual void drawGl (int w, int h) = 0;
    /** Frees what createGl made; called while its context is still active. Safe if createGl failed. */
    virtual void destroyGl() = 0;
};
