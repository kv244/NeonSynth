// The approved 3D look of the visualizer (roadmap v1.18.4): the last 48 cycles of the wave as a
// landscape, newest in front, with glints on the ridges and dust falling from the front line.
#pragma once
#include <JuceHeader.h>

struct Scene
{
    static constexpr int points = 256, rows = 48, maxDust = 700, maxGlints = 80;
    using Cycle = std::array<float, points>;

    Scene() { reset(); }

    void reset()
    {
        history.assign (rows, Cycle {});
        dust.clear();
        glints.clear();
        rnd.setSeed (5);
        frame = 0;
    }

    /** Moves the scene on by one tick (30 a second): a new cycle in front, everything else back. */
    void step (const Cycle& newest)
    {
        history.push_front (newest);
        history.pop_back();

        float level = 0;
        for (float v : history[0])
            level = juce::jmax (level, std::abs (v));

        for (auto& p : dust)
        {
            p.pos.x += p.vel.x;  p.pos.y += p.vel.y;  p.pos.z += p.vel.z;
            p.vel.y -= 0.0006f;
            p.life -= 0.014f;
        }

        for (auto& s : glints) { s.row += 1; s.life -= 0.045f; }

        std::erase_if (dust, [] (const Dust& p) { return p.life <= 0; });
        std::erase_if (glints, [] (const Glint& s) { return s.life <= 0 || s.row > rows - 2; });

        const int births = level > 0.02f ? (frame < 4 ? 130 : juce::roundToInt (26 * level)) : 0;

        for (int i = 0; i < births && (int) dust.size() < maxDust; ++i)
            dust.push_back ({ at (0, rnd.nextInt (points)),
                              { (rnd.nextFloat() - 0.5f) * 0.02f, 0.008f + rnd.nextFloat() * 0.022f, (rnd.nextFloat() - 0.7f) * 0.015f },
                              0.5f + rnd.nextFloat() * 0.5f, rnd.nextFloat() * 6.28f, rnd.nextInt (3) == 0, rnd.nextInt (7) == 0 });

        const int newGlints = level > 0.02f ? 6 + juce::roundToInt (level * 8) : 0;

        for (int i = 0; i < newGlints && (int) glints.size() < maxGlints; ++i)   // glints sit on crests
        {
            const int row = (int) (rnd.nextFloat() * rnd.nextFloat() * 34.0f);
            const auto& c = history[(size_t) row];
            int k = 4 + rnd.nextInt (points - 8);

            for (int j = 0; j < 40 && k > 2 && k < points - 3; ++j)
            {
                if (c[(size_t) k + 1] > c[(size_t) k])       ++k;
                else if (c[(size_t) k - 1] > c[(size_t) k])  --k;
                else break;
            }

            glints.push_back ({ row, juce::jlimit (2, points - 3, k + rnd.nextInt (45) - 22), 1.0f, 0.5f + rnd.nextFloat(), rnd.nextInt (4) == 0 });
        }

        ++frame;
    }

    /** Draws the whole scene, w by h real pixels. */
    void draw (juce::Graphics& g, int w, int h)
    {
        using namespace juce;

        if (h != spriteHeight)
            makeSprites (h);

        const float u = (float) h / 1080.0f, t = (float) frame / 30.0f;
        const Camera cam { 0.26f * std::sin (t * 0.6f + 0.4f), -0.46f, 3.7f, -0.28f, (float) w, (float) h };
        Point<float> q;
        float d = 0;

        g.fillAll (background);

        for (int row = rows - 1; row >= 0; --row)
        {
            const float age = (float) row / (rows - 1), fade = (1 - age) * (1 - age);
            const Colour c = age < 0.5f ? teal.interpolatedWith (violet, age * 2)
                                        : violet.interpolatedWith (Colour (0xffff4fd8), age * 2 - 1);
            Path p;

            for (int k = 0; k < points; k += (row == 0 || k + 2 >= points ? 1 : 2))
            {
                cam.project (at (row, k), q, d);
                if (k == 0) p.startNewSubPath (q); else p.lineTo (q);
            }

            Path body (p);
            Vec right = at (row, points - 1), left = at (row, 0);
            right.y = left.y = row == 0 ? -1.6f : -0.68f;
            cam.project (right, q, d);  body.lineTo (q);
            cam.project (left, q, d);   body.lineTo (q);
            body.closeSubPath();

            if (row == 0) g.setGradientFill (ColourGradient (background.interpolatedWith (c, 0.22f), 0, (float) h * 0.55f, background, 0, (float) h, false));
            else          g.setColour (background.interpolatedWith (c, 0.13f * (1 - age)));

            g.fillPath (body);

            if (row == 0)
                for (auto [width, alpha] : { std::pair { 34.0f, 0.06f }, { 18.0f, 0.12f }, { 10.0f, 0.25f } })
                    stroke (g, p, teal.withAlpha (alpha), width * u);

            stroke (g, p, row == 0 ? teal.brighter (0.8f) : c.withAlpha (0.30f + 0.65f * fade),
                    (row == 0 ? 4.5f : 1.5f + 1.3f * fade) * u);
        }

        for (auto& s : glints)
            if (cam.project (at (s.row, s.k), q, d))
                star (g, q, 60.0f * s.size * u / d * 1.3f, std::sin (s.life * MathConstants<float>::pi) * 0.95f,
                      s.warm ? amber : teal, s.warm ? haloAmber : haloTeal);

        for (auto& p : dust)
        {
            if (! cam.project (p.pos, q, d))
                continue;

            const float alpha = jmin (1.0f, p.life * 1.4f) * (0.55f + 0.45f * std::sin (p.phase + (float) frame * 0.45f));

            if (p.star)
            {
                star (g, q, 34.0f * u / d, alpha, p.warm ? amber : teal, p.warm ? haloAmber : haloTeal);
                continue;
            }

            const Image& dot = d > 3.0f ? (p.warm ? smallAmber : smallTeal) : (p.warm ? dotAmber : dotTeal);
            g.setOpacity (alpha);
            g.drawImageAt (dot, roundToInt (q.x) - dot.getWidth() / 2, roundToInt (q.y) - dot.getHeight() / 2);
        }
    }

    // open to GlScene, which draws the same scene with OpenGL
    struct Vec { float x, y, z; };
    struct Dust { Vec pos, vel; float life, phase; bool warm, star; };
    struct Glint { int row, k; float life, size; bool warm; };

    struct Camera
    {
        float yaw, pitch, distance, centreY, w, h;

        bool project (Vec a, juce::Point<float>& out, float& depth) const
        {
            const float c = std::cos (yaw), s = std::sin (yaw), cp = std::cos (pitch), sp = std::sin (pitch);
            const float x = c * a.x + s * a.z, z1 = -s * a.x + c * a.z, y0 = a.y - centreY;
            const float y = cp * y0 - sp * z1, z = sp * y0 + cp * z1 + distance;
            depth = z;
            if (z < 0.1f) return false;
            const float f = 1.25f * h / z;
            out = { w * 0.5f + x * f, h * 0.5f - y * f };
            return true;
        }
    };

    Vec at (int row, int k) const
    {
        return { 4.6f * ((float) k / (points - 1) - 0.5f), 0.62f * history[(size_t) row][(size_t) k],
                 -1.25f + 4.6f * (float) row / (rows - 1) };
    }

    static void stroke (juce::Graphics& g, const juce::Path& p, juce::Colour c, float width)
    {
        g.setColour (c);
        g.strokePath (p, juce::PathStrokeType (width, juce::PathStrokeType::mitered));
    }

    static void star (juce::Graphics& g, juce::Point<float> q, float r, float alpha, juce::Colour c, const juce::Image& halo)
    {
        const int n = halo.getWidth();
        g.setOpacity (alpha);
        g.drawImageAt (halo, juce::roundToInt (q.x) - n / 2, juce::roundToInt (q.y) - n / 2);

        const float t = r * 0.07f;
        juce::Path p;
        p.startNewSubPath (q.x - r, q.y);
        p.lineTo (q.x - t, q.y - t);  p.lineTo (q.x, q.y - r);
        p.lineTo (q.x + t, q.y - t);  p.lineTo (q.x + r, q.y);
        p.lineTo (q.x + t, q.y + t);  p.lineTo (q.x, q.y + r);
        p.lineTo (q.x - t, q.y + t);
        p.closeSubPath();
        g.setColour (c.interpolatedWith (juce::Colours::white, 0.7f).withAlpha (alpha));
        g.fillPath (p);
    }

    void makeSprites (int h)
    {
        using namespace juce;
        spriteHeight = h;
        const float u = (float) h / 1080.0f;

        auto halo = [&] (Colour c)
        {
            const int n = jmax (4, roundToInt (44 * u));
            const float half = (float) n * 0.5f;
            Image i (Image::ARGB, n, n, true, SoftwareImageType());
            Graphics g (i);
            ColourGradient gradient (c.withAlpha (0.55f), half, half, c.withAlpha (0.0f), (float) n, half, true);
            gradient.addColour (0.12, c.withAlpha (0.30f));
            gradient.addColour (0.5, c.withAlpha (0.0f));
            g.setGradientFill (gradient);
            g.fillEllipse (0, 0, (float) n, (float) n);
            return i;
        };

        auto dot = [&] (Colour c, float size)
        {
            const float n = jmax (2.0f, size * u);
            Image i (Image::ARGB, roundToInt (n), roundToInt (n), true, SoftwareImageType());
            Graphics g (i);
            g.setColour (c.withAlpha (0.35f));
            g.fillEllipse (0, 0, n, n);
            g.setColour (c.interpolatedWith (Colours::white, 0.6f));
            g.fillEllipse (n * 0.28f, n * 0.28f, n * 0.44f, n * 0.44f);
            return i;
        };

        haloTeal = halo (teal);        haloAmber = halo (amber);
        dotTeal = dot (teal, 10);      dotAmber = dot (amber, 10);
        smallTeal = dot (teal, 5);     smallAmber = dot (amber, 5);
    }

    const juce::Colour background { 0xff05070f }, teal { 0xff2ff3e0 }, violet { 0xff9c6cff }, amber { 0xffffb319 };
    std::deque<Cycle> history;
    std::vector<Dust> dust;
    std::vector<Glint> glints;
    juce::Random rnd;
    juce::Image haloTeal, haloAmber, dotTeal, dotAmber, smallTeal, smallAmber;
    int spriteHeight = 0, frame = 0;
};
