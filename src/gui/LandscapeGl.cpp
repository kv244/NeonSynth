// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "gui/LandscapeGl.h"
#include <cstddef>

namespace
{
    const char* const vertexShader = R"(#version 150
        in vec2 position; in vec2 uv; in vec4 colour; in float kind;
        uniform vec2 size;
        out vec2 fuv; out vec4 fcolour; flat out int fkind;
        void main()
        {
            gl_Position = vec4 (position.x / size.x * 2.0 - 1.0, 1.0 - position.y / size.y * 2.0, 0.0, 1.0);
            fuv = uv; fcolour = colour; fkind = int (kind + 0.5);
        })";

    const char* const fragmentShader = R"(#version 150
        in vec2 fuv; in vec4 fcolour; flat in int fkind;
        uniform vec4 background;
        out vec4 result;
        void main()
        {
            vec4 c = fcolour;
            if (fkind == 1)        // line: distance from its middle, half its width
                c.a *= clamp (fuv.y + 0.5 - abs (fuv.x), 0.0, 1.0);
            else if (fkind == 2)   // the front body fades downwards
                c = mix (c, background, clamp ((fuv.y - 0.55) / 0.45, 0.0, 1.0));
            else if (fkind == 3)   // halo
            {
                float r = length (fuv);
                c.a *= r < 0.12 ? mix (0.55, 0.30, r / 0.12) : 0.30 * clamp ((0.5 - r) / 0.38, 0.0, 1.0);
            }
            else if (fkind == 4)   // dot with a light heart
            {
                float r = length (fuv), px = fwidth (r);
                float core = clamp ((0.44 - r) / px + 0.5, 0.0, 1.0);
                c = vec4 (mix (c.rgb, vec3 (1.0), 0.6 * core), c.a * max (core, 0.35 * clamp ((1.0 - r) / px + 0.5, 0.0, 1.0)));
            }
            else if (fkind == 5)   // star with tapered rays
            {
                vec2 p = abs (fuv);
                float a = max (p.x, p.y), b = min (p.x, p.y);
                c.a *= clamp ((0.07 - 0.07 * a - 0.93 * b) / 0.9326 / max (fwidth (fuv.x), 1.0e-5) + 0.5, 0.0, 1.0);
            }
            result = c;
        })";

    /** Compiles one shader; adds the compiler's words to `problems` if it fails. */
    juce::uint32 compile (GLenum type, const char* source, juce::String& problems)
    {
        using namespace juce::gl;
        const auto id = glCreateShader (type);
        glShaderSource (id, 1, &source, nullptr);
        glCompileShader (id);
        GLint ok = 0;
        glGetShaderiv (id, GL_COMPILE_STATUS, &ok);
        if (ok == 0)
        {
            std::array<char, 1024> log {};
            glGetShaderInfoLog (id, (GLsizei) log.size() - 1, nullptr, log.data());
            problems << "shader: " << log.data();
        }
        return id;
    }
}

juce::String LandscapeGl::create()
{
    using namespace juce::gl;
    if (glCreateShader == nullptr || glGenVertexArrays == nullptr || glBindVertexArray == nullptr)
        return "no OpenGL 3.2";

    juce::String problems;
    const auto vertex = compile (GL_VERTEX_SHADER, vertexShader, problems), fragment = compile (GL_FRAGMENT_SHADER, fragmentShader, problems);
    program = glCreateProgram();
    glAttachShader (program, vertex);
    glAttachShader (program, fragment);
    juce::uint32 location = 0;
    for (const auto* name : { "position", "uv", "colour", "kind" })
        glBindAttribLocation (program, location++, name);
    glLinkProgram (program);
    glDeleteShader (vertex);
    glDeleteShader (fragment);
    GLint ok = 0;
    glGetProgramiv (program, GL_LINK_STATUS, &ok);
    if (ok == 0)
        return problems.isNotEmpty() ? problems : juce::String ("the shaders did not link");

    sizeUniform = glGetUniformLocation (program, "size");
    backgroundUniform = glGetUniformLocation (program, "background");

    glGenVertexArrays (1, &array);
    glBindVertexArray (array);
    glGenBuffers ((GLsizei) buffers.size(), buffers.data());
    glBindBuffer (GL_ARRAY_BUFFER, buffers[0]);
    glBindBuffer (GL_ELEMENT_ARRAY_BUFFER, buffers[1]);
    const auto attribute = [] (GLuint index, GLint count, GLenum type, GLboolean normalised, std::size_t offset)
    {
        glEnableVertexAttribArray (index);
        glVertexAttribPointer (index, count, type, normalised, (GLsizei) sizeof (Vertex), reinterpret_cast<const void*> (offset));   // NOLINT(performance-no-int-to-ptr): an offset into the buffer, as OpenGL wants it
    };
    attribute (0, 2, GL_FLOAT, GL_FALSE, offsetof (Vertex, x));
    attribute (1, 2, GL_FLOAT, GL_FALSE, offsetof (Vertex, u));
    attribute (2, 4, GL_UNSIGNED_BYTE, GL_TRUE, offsetof (Vertex, rgba));
    attribute (3, 1, GL_FLOAT, GL_FALSE, offsetof (Vertex, kind));
    glBindVertexArray (0);
    return {};
}

void LandscapeGl::destroy()
{
    using namespace juce::gl;
    if (program != 0)
        glDeleteProgram (program);
    if (array != 0)
    {
        glDeleteBuffers ((GLsizei) buffers.size(), buffers.data());
        glDeleteVertexArrays (1, &array);
    }
    program = array = 0;
}

void LandscapeGl::draw (const LandscapeScene& scene, int w, int h)
{
    using namespace juce::gl;
    if (array == 0 || w <= 0 || h <= 0)
        return;
    build (scene, w, h);

    glViewport (0, 0, w, h);
    glDisable (GL_DEPTH_TEST);
    glDisable (GL_CULL_FACE);
    glDisable (GL_SCISSOR_TEST);
    const auto bg = LandscapeScene::background;
    glClearColor (bg.getFloatRed(), bg.getFloatGreen(), bg.getFloatBlue(), 1.0f);
    glClear (GL_COLOR_BUFFER_BIT);
    glEnable (GL_BLEND);
    glBlendFuncSeparate (GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram (program);
    glUniform2f (sizeUniform, (float) w, (float) h);
    glUniform4f (backgroundUniform, bg.getFloatRed(), bg.getFloatGreen(), bg.getFloatBlue(), 1.0f);
    glBindVertexArray (array);
    glBindBuffer (GL_ARRAY_BUFFER, buffers[0]);
    glBufferData (GL_ARRAY_BUFFER, (GLsizeiptr) (vertices.size() * sizeof (Vertex)), vertices.data(), GL_STREAM_DRAW);
    glBufferData (GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr) (indices.size() * sizeof (juce::uint32)), indices.data(), GL_STREAM_DRAW);
    glDrawElements (GL_TRIANGLES, (GLsizei) indices.size(), GL_UNSIGNED_INT, nullptr);
    glBindVertexArray (0);
    glUseProgram (0);
}

//==============================================================================
void LandscapeGl::add (Pt p, float u, float v, juce::Colour c, Kind kind)
{
    vertices.push_back ({ p.x, p.y, u, v, { c.getRed(), c.getGreen(), c.getBlue(), c.getAlpha() }, (float) kind });
}

void LandscapeGl::strip (int pairs)
{
    const auto end = (juce::uint32) vertices.size();
    for (auto i = end - (juce::uint32) pairs * 2; i + 3 < end; i += 2)
        for (const juce::uint32 corner : { 0u, 1u, 2u, 2u, 1u, 3u })
            indices.push_back (i + corner);
}

void LandscapeGl::addLine (const std::vector<Pt>& p, juce::Colour c, float width)
{
    const int n = (int) p.size();
    if (n < 2)
        return;
    const float half = width * 0.5f, reach = half + 1.0f;   // a pixel more, for the soft edge
    const auto normal = [&p] (int a, int b)
    {
        const auto d = p[(size_t) b] - p[(size_t) a];
        const float length = juce::jmax (1.0e-4f, d.getDistanceFromOrigin());
        return Pt (-d.y / length, d.x / length);
    };

    for (int i = 0; i < n; ++i)
    {
        // Each point is pushed out along the mean of its two segments' normals (a mitre, at most twice the width).
        const auto before = normal (juce::jmax (0, i - 1), juce::jmax (1, i)), after = normal (juce::jmin (i, n - 2), juce::jmin (i + 1, n - 1));
        auto mean = before + after;
        mean = mean / juce::jmax (1.0e-3f, mean.getDistanceFromOrigin());
        const float mitre = juce::jmin (2.0f, 1.0f / juce::jmax (0.05f, mean.x * before.x + mean.y * before.y));
        add (p[(size_t) i] + mean * (reach * mitre), reach, half, c, Kind::line);
        add (p[(size_t) i] - mean * (reach * mitre), -reach, half, c, Kind::line);
    }
    strip (n);
}

void LandscapeGl::addSprite (Pt centre, float radius, juce::Colour c, Kind kind)
{
    // Dots and stars get a pixel more all round, for their soft edge.
    const float e = kind == Kind::halo ? 1.0f : 1.0f + 1.0f / juce::jmax (1.0f, radius);
    for (const float y : { -e, e })
        for (const float x : { -e, e })
            add ({ centre.x + x * radius, centre.y + y * radius }, x, y, c, kind);
    strip (2);
}

void LandscapeGl::addStar (Pt centre, float radius, float alpha, juce::Colour c, float unit)
{
    addSprite (centre, LandscapeScene::haloRadius * unit, c.withAlpha (alpha), Kind::halo);
    addSprite (centre, radius, c.interpolatedWith (juce::Colours::white, 0.7f).withAlpha (alpha), Kind::star);
}

void LandscapeGl::build (const LandscapeScene& scene, int w, int h)
{
    constexpr int points = LandscapeScene::points;
    vertices.clear();
    indices.clear();
    const float unit = (float) h / 1080.0f;   // sizes are given for 1080 lines
    const auto camera = scene.cameraFor (w, h);
    Pt q;
    float depth = 0.0f;

    for (int r = LandscapeScene::rows - 1; r >= 0; --r)   // back to front: each row's body hides what is behind it
    {
        const auto style = LandscapeScene::styleOf (r);
        const auto kind = r == 0 ? Kind::frontBody : Kind::flat;
        row.clear();
        for (int k = 0; k < points; k += (r == 0 || k + 2 >= points ? 1 : 2))
        {
            auto p = scene.at (r, k);
            camera.project (p, q, depth);
            row.push_back (q);
            add (q, 0.0f, q.y / (float) h, style.body, kind);
            p.y = LandscapeScene::floorOf (r);
            camera.project (p, q, depth);
            add (q, 0.0f, q.y / (float) h, style.body, kind);
        }
        strip ((int) row.size());

        if (r == 0)
            for (const auto& glow : LandscapeScene::frontGlow)
                addLine (row, LandscapeScene::teal.withAlpha (glow.alpha), glow.width * unit);
        addLine (row, style.line, style.width * unit);
    }

    for (const auto& s : scene.getGlints())
        if (camera.project (scene.at (s.row, s.k), q, depth))
            addStar (q, LandscapeScene::glintRadius * s.size * unit / depth, LandscapeScene::glintAlpha (s), s.warm ? LandscapeScene::amber : LandscapeScene::teal, unit);

    for (const auto& d : scene.getDust())
    {
        if (! camera.project (d.pos, q, depth))
            continue;
        const auto colour = d.warm ? LandscapeScene::amber : LandscapeScene::teal;
        if (d.star)
            addStar (q, LandscapeScene::starRadius * unit / depth, scene.dustAlpha (d), colour, unit);
        else
            addSprite (q, (depth > LandscapeScene::dotsShrinkAt ? LandscapeScene::farDot : LandscapeScene::nearDot) * unit, colour.withAlpha (scene.dustAlpha (d)), Kind::dot);
    }
}
