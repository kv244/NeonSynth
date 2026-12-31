// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/LandscapeScene.h"
#include "gui/LandscapeGl.h"

LandscapeScene::LandscapeScene()
    : history ((size_t) rows, VisualizerInput::Cycle {})
{
    dust.reserve ((size_t) maxDust);
    glints.reserve ((size_t) maxGlints);
}

LandscapeScene::~LandscapeScene() = default;

void LandscapeScene::setDetail (int detail)
{
    // Too slow: thin the dust first, it costs the most, then the glints. The landscape always stays.
    static constexpr std::array<int, maxDetail + 1> dustAt { 0, 0, 250, maxDust };
    detail = juce::jlimit (0, maxDetail, detail);
    dustLimit = dustAt[(size_t) detail];
    glintLimit = detail == 0 ? 0 : maxGlints;
    if ((int) dust.size() > dustLimit)
        dust.resize ((size_t) dustLimit);
    if ((int) glints.size() > glintLimit)
        glints.resize ((size_t) glintLimit);
}

void LandscapeScene::step (const VisualizerInput& input)
{
    history.push_front (input.cycle);
    history.pop_back();

    for (auto& d : dust)
    {
        d.pos.x += d.vel.x;
        d.pos.y += d.vel.y;
        d.pos.z += d.vel.z;
        d.vel.y -= 0.0006f;   // gravity
        d.life -= 0.014f;
    }
    for (auto& g : glints)
    {
        ++g.row;   // it sits on its ridge
        g.life -= 0.045f;
    }
    std::erase_if (dust, [] (const Dust& d) { return d.life <= 0.0f; });
    std::erase_if (glints, [] (const Glint& g) { return g.life <= 0.0f || g.row > rows - 2; });

    float level = 0.0f;
    for (const float v : history.front())
        level = juce::jmax (level, std::abs (v));

    if (level > 0.02f)
    {
        addDust (juce::roundToInt (26.0f * level), 0.0f);
        addGlints (6 + juce::roundToInt (level * 8.0f));
    }
    if (input.noteStarts > 0)
        addDust (36 * juce::jmin (4, input.noteStarts), 0.018f);

    ++frame;
}

void LandscapeScene::addDust (int howMany, float lift)
{
    for (int i = 0; i < howMany && (int) dust.size() < dustLimit; ++i)
    {
        const auto from = at (0, random.nextInt (points));
        const float vx = (random.nextFloat() - 0.5f) * 0.02f;
        const float vy = 0.008f + lift + random.nextFloat() * 0.022f;
        const float vz = (random.nextFloat() - 0.7f) * 0.015f;
        const float life = 0.5f + random.nextFloat() * 0.5f, phase = random.nextFloat() * juce::MathConstants<float>::twoPi;
        const bool warm = random.nextInt (3) == 0, star = random.nextInt (7) == 0;
        dust.push_back ({ from, { vx, vy, vz }, life, phase, warm, star });
    }
}

void LandscapeScene::addGlints (int howMany)
{
    for (int i = 0; i < howMany && (int) glints.size() < glintLimit; ++i)
    {
        // Climb from a random point to the crest beside it, then stray a little from it.
        const int row = (int) (random.nextFloat() * random.nextFloat() * 34.0f);
        const auto& c = history[(size_t) row];
        int k = 4 + random.nextInt (points - 8);
        for (int j = 0; j < 40 && k > 2 && k < points - 3; ++j)
        {
            if (c[(size_t) k + 1] > c[(size_t) k])       ++k;
            else if (c[(size_t) k - 1] > c[(size_t) k])  --k;
            else break;
        }
        k = juce::jlimit (2, points - 3, k + random.nextInt (45) - 22);
        const float size = 0.5f + random.nextFloat();
        glints.push_back ({ row, k, 1.0f, size, random.nextInt (4) == 0 });
    }
}

//==============================================================================
LandscapeScene::Camera LandscapeScene::cameraFor (int w, int h) const noexcept
{
    const float seconds = (float) frame / 30.0f;
    return { 0.26f * std::sin (seconds * 0.6f + 0.4f), -0.46f, 3.7f, -0.28f, (float) w, (float) h };
}

LandscapeScene::RowStyle LandscapeScene::styleOf (int row) const noexcept
{
    const float age = (float) row / (float) (rows - 1), fade = (1.0f - age) * (1.0f - age);
    const auto colour = age < 0.5f ? teal.interpolatedWith (violet, age * 2.0f)
                                   : violet.interpolatedWith (magenta, age * 2.0f - 1.0f);
    if (row == 0)
        return { teal.brighter (0.8f), background.interpolatedWith (colour, 0.22f), 4.5f };
    return { colour.withAlpha (0.30f + 0.65f * fade), background.interpolatedWith (colour, 0.13f * (1.0f - age)), 1.5f + 1.3f * fade };
}

float LandscapeScene::dustAlpha (const Dust& d) const noexcept
{
    const float twinkle = 0.55f + 0.45f * std::sin (d.phase + (float) frame * 0.45f);
    return juce::jlimit (0.0f, 1.0f, juce::jmin (1.0f, d.life * 1.4f) * twinkle);
}

float LandscapeScene::glintAlpha (const Glint& g) noexcept
{
    return juce::jlimit (0.0f, 1.0f, std::sin (g.life * juce::MathConstants<float>::pi) * 0.95f);   // in and out again
}

//==============================================================================
juce::String LandscapeScene::createGl()
{
    gl = std::make_unique<LandscapeGl>();
    return gl->create();
}

void LandscapeScene::drawGl (int w, int h)
{
    if (gl != nullptr)
        gl->draw (*this, w, h);
}

void LandscapeScene::destroyGl()
{
    if (gl != nullptr)
        gl->destroy();
    gl.reset();
}

//==============================================================================
namespace
{
    void stroke (juce::Graphics& g, const juce::Path& p, juce::Colour c, float width)
    {
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType (width, juce::PathStrokeType::mitered));
    }

    /** A star with four tapered rays of length r, over its halo. */
    void drawStar (juce::Graphics& g, juce::Point<float> q, float r, float alpha, juce::Colour c, const juce::Image& halo)
    {
        const int half = halo.getWidth() / 2;
        g.setOpacity (alpha);
        g.drawImageAt (halo, juce::roundToInt (q.x) - half, juce::roundToInt (q.y) - half);

        const float t = r * 0.07f;
        juce::Path p;
        p.startNewSubPath (q.x - r, q.y);
        p.lineTo (q.x - t, q.y - t);
        p.lineTo (q.x, q.y - r);
        p.lineTo (q.x + t, q.y - t);
        p.lineTo (q.x + r, q.y);
        p.lineTo (q.x + t, q.y + t);
        p.lineTo (q.x, q.y + r);
        p.lineTo (q.x - t, q.y + t);
        p.closeSubPath();
        g.setColour (c.interpolatedWith (juce::Colours::white, 0.7f).withAlpha (alpha));
        g.fillPath (p);
    }
}

void LandscapeScene::drawSoftware (juce::Graphics& g, int w, int h)
{
    if (h != spriteHeight)
        makeSprites (h);

    const float u = (float) h / 1080.0f;   // sizes are given for 1080 lines
    const auto camera = cameraFor (w, h);
    juce::Point<float> q;
    float depth = 0.0f;

    g.fillAll (background);

    for (int row = rows - 1; row >= 0; --row)   // back to front: each row's body hides what is behind it
    {
        const auto style = styleOf (row);
        juce::Path line;
        for (int k = 0; k < points; k += (row == 0 || k + 2 >= points ? 1 : 2))
        {
            camera.project (at (row, k), q, depth);
            if (k == 0) line.startNewSubPath (q);
            else        line.lineTo (q);
        }

        juce::Path body (line);
        auto right = at (row, points - 1), left = at (row, 0);
        right.y = left.y = floorOf (row);
        camera.project (right, q, depth);
        body.lineTo (q);
        camera.project (left, q, depth);
        body.lineTo (q);
        body.closeSubPath();

        if (row == 0)
            g.setGradientFill (juce::ColourGradient (style.body, 0.0f, (float) h * 0.55f, background, 0.0f, (float) h, false));
        else
            g.setColour (style.body);
        g.fillPath (body);

        if (row == 0)
            for (const auto& glow : frontGlow)
                stroke (g, line, teal.withAlpha (glow.alpha), glow.width * u);
        stroke (g, line, style.line, style.width * u);
    }

    for (const auto& s : glints)
        if (camera.project (at (s.row, s.k), q, depth))
            drawStar (g, q, glintRadius * s.size * u / depth, glintAlpha (s), s.warm ? amber : teal, s.warm ? haloAmber : haloTeal);

    for (const auto& d : dust)
    {
        if (! camera.project (d.pos, q, depth))
            continue;
        if (d.star)
        {
            drawStar (g, q, starRadius * u / depth, dustAlpha (d), d.warm ? amber : teal, d.warm ? haloAmber : haloTeal);
            continue;
        }
        const auto& dot = depth > dotsShrinkAt ? (d.warm ? smallAmber : smallTeal) : (d.warm ? dotAmber : dotTeal);
        g.setOpacity (dustAlpha (d));
        g.drawImageAt (dot, juce::roundToInt (q.x) - dot.getWidth() / 2, juce::roundToInt (q.y) - dot.getHeight() / 2);
    }
}

void LandscapeScene::makeSprites (int h)
{
    spriteHeight = h;
    const float u = (float) h / 1080.0f;

    const auto halo = [u] (juce::Colour c)
    {
        const int n = juce::jmax (4, juce::roundToInt (2.0f * haloRadius * u));
        const float half = (float) n * 0.5f;
        juce::Image image (juce::Image::ARGB, n, n, true, juce::SoftwareImageType());
        juce::Graphics g (image);
        juce::ColourGradient gradient (c.withAlpha (0.55f), half, half, c.withAlpha (0.0f), (float) n, half, true);
        gradient.addColour (0.12, c.withAlpha (0.30f));
        gradient.addColour (0.5, c.withAlpha (0.0f));
        g.setGradientFill (gradient);
        g.fillEllipse (0.0f, 0.0f, (float) n, (float) n);
        return image;
    };
    const auto dot = [u] (juce::Colour c, float size)
    {
        const int n = juce::jmax (2, juce::roundToInt (size * u));
        const auto across = (float) n;
        juce::Image image (juce::Image::ARGB, n, n, true, juce::SoftwareImageType());
        juce::Graphics g (image);
        g.setColour (c.withAlpha (0.35f));
        g.fillEllipse (0.0f, 0.0f, across, across);
        g.setColour (c.interpolatedWith (juce::Colours::white, 0.6f));
        g.fillEllipse (across * 0.28f, across * 0.28f, across * 0.44f, across * 0.44f);
        return image;
    };

    haloTeal  = halo (teal);
    haloAmber = halo (amber);
    dotTeal   = dot (teal, 2.0f * nearDot);
    dotAmber  = dot (amber, 2.0f * nearDot);
    smallTeal  = dot (teal, 2.0f * farDot);
    smallAmber = dot (amber, 2.0f * farDot);
}
