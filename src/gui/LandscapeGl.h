// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <vector>
#include "gui/LandscapeScene.h"

/**
    Draws the LandscapeScene with OpenGL 3.2 (v1.18.4). Every frame the scene is projected on the
    processor, as drawSoftware() does, and sent as one buffer of triangles in one draw call, back
    to front. The fragment shader gives each triangle its look by its kind: a soft-edged line, a
    halo, a dot or a star, so nothing depends on the driver's own line or point drawing.

    Why OpenGL: at 1920 x 1080 on the PC this was planned on (Iris Xe), JUCE's own drawing took
    42 ms a frame in software and 121 ms with Direct2D, and this 4 ms; 30 frames a second allow 33.

    Every function needs the active context createGl() was given.
*/
class LandscapeGl
{
public:
    /** Why it can't draw here, or an empty string. */
    juce::String create();
    void destroy();
    void draw (const LandscapeScene& scene, int w, int h);

private:
    enum class Kind { flat = 0, line = 1, frontBody = 2, halo = 3, dot = 4, star = 5 };   // the shader's numbers
    struct Vertex { float x, y, u, v; std::array<juce::uint8, 4> rgba; float kind; };
    using Pt = juce::Point<float>;

    void build (const LandscapeScene& scene, int w, int h);
    void add (Pt p, float u, float v, juce::Colour c, Kind kind);
    /** Joins the last `pairs` pairs of vertices into a strip. */
    void strip (int pairs);
    void addLine (const std::vector<Pt>& p, juce::Colour c, float width);
    void addSprite (Pt centre, float radius, juce::Colour c, Kind kind);
    void addStar (Pt centre, float radius, float alpha, juce::Colour c, float unit);

    std::vector<Vertex> vertices;
    std::vector<juce::uint32> indices;
    std::vector<Pt> row;
    juce::uint32 program = 0, array = 0;
    std::array<juce::uint32, 2> buffers {};
    int sizeUniform = -1, backgroundUniform = -1;
};
