// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <deque>
#include <memory>
#include <vector>
#include "gui/VisualizerScene.h"

class LandscapeGl;

/**
    The visualizer's landscape (v1.18.4): the last 48 ticks of the wave as lines in perspective,
    the newest in front, receding from teal to violet. Left to right is one cycle, front to back is
    time (1.6 seconds), so a steady wave makes long ridges and a filter sweep changes the ground as
    it travels back. The camera sways slowly.

    The rest is decoration: glints light up on the crests and travel back with them, dust falls
    from the front line, and each note that starts throws up a burst of it. Brightness never jumps
    with a note, only the number of sparks does: a sequencer can start more than three notes a
    second, and WCAG 2.3.1 allows at most three flashes.

    The geometry (at(), Camera) is shared by both ways of drawing: drawSoftware() here, and
    LandscapeGl, which turns the same scene into one buffer of triangles.
*/
class LandscapeScene final : public VisualizerScene
{
public:
    static constexpr int points = VisualizerInput::points, rows = 48, maxDust = 700, maxGlints = 80;

    LandscapeScene();
    ~LandscapeScene() override;

    void setDetail (int detail) override;
    void step (const VisualizerInput& input) override;
    void drawSoftware (juce::Graphics& g, int w, int h) override;
    juce::String createGl() override;
    void drawGl (int w, int h) override;
    void destroyGl() override;

    //==========================================================================
    // The scene itself, read by both renderers and the tests.
    struct Vec { float x, y, z; };
    struct Dust { Vec pos, vel; float life, phase; bool warm, star; };
    struct Glint { int row, k; float life, size; bool warm; };

    /** Turns a point of the scene into a pixel. */
    struct Camera
    {
        float yaw, pitch, distance, centreY, w, h;

        /** False for a point too close to the camera to draw. */
        bool project (Vec a, juce::Point<float>& out, float& depth) const noexcept
        {
            const float c = std::cos (yaw), s = std::sin (yaw), cp = std::cos (pitch), sp = std::sin (pitch);
            const float x = c * a.x + s * a.z, z1 = -s * a.x + c * a.z, y0 = a.y - centreY;
            const float y = cp * y0 - sp * z1, z = sp * y0 + cp * z1 + distance;
            depth = z;
            if (z < 0.1f)
                return false;
            const float f = 1.25f * h / z;
            out = { w * 0.5f + x * f, h * 0.5f - y * f };
            return true;
        }
    };

    Camera cameraFor (int w, int h) const noexcept;

    /** Point k of a row in the scene's space; row 0 is the newest, in front. */
    Vec at (int row, int k) const noexcept
    {
        return { 4.6f * ((float) k / (float) (points - 1) - 0.5f), 0.62f * history[(size_t) row][(size_t) k],
                 -1.25f + 4.6f * (float) row / (float) (rows - 1) };
    }

    /** Where the ground under a row is cut off, for the dark body that hides the rows behind. */
    static float floorOf (int row) noexcept   { return row == 0 ? -1.6f : -0.68f; }

    /** How a row is drawn; the same numbers in both renderers. */
    struct RowStyle { juce::Colour line, body; float width; };
    static RowStyle styleOf (int row) noexcept;

    float dustAlpha (const Dust& d) const noexcept;
    static float glintAlpha (const Glint& g) noexcept;

    /** The front line's glow: soft strokes under it, wide and faint to narrow and brighter (at 1080 lines). */
    struct Halo { float width, alpha; };
    static constexpr std::array<Halo, 3> frontGlow { { { 34.0f, 0.06f }, { 18.0f, 0.12f }, { 10.0f, 0.25f } } };

    // Sprite sizes at 1080 lines; the first two are for depth 1 and shrink with the distance.
    static constexpr float glintRadius = 78.0f, starRadius = 34.0f, haloRadius = 22.0f, nearDot = 5.0f, farDot = 2.5f;
    static constexpr float dotsShrinkAt = 3.0f;   // the depth where the dust's dots become small ones

    const std::vector<Dust>& getDust() const noexcept     { return dust; }
    const std::vector<Glint>& getGlints() const noexcept  { return glints; }

    static inline const juce::Colour background { 0xff05070f }, teal { 0xff2ff3e0 }, violet { 0xff9c6cff },
                                     magenta { 0xffff4fd8 }, amber { 0xffffb319 };

private:
    void addDust (int howMany, float lift);
    void addGlints (int howMany);
    void makeSprites (int h);

    std::deque<VisualizerInput::Cycle> history;
    std::vector<Dust> dust;
    std::vector<Glint> glints;
    juce::Random random { 5 };   // a fixed seed: the same sound draws the same picture
    int frame = 0;
    int dustLimit = maxDust, glintLimit = maxGlints;

    // drawSoftware's sprites, made again when the height changes.
    juce::Image haloTeal, haloAmber, dotTeal, dotAmber, smallTeal, smallAmber;
    int spriteHeight = 0;

    std::unique_ptr<LandscapeGl> gl;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LandscapeScene)
};
