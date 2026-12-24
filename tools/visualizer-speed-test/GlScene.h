// The scene of Scene.h drawn by the graphics chip: one vertex buffer, one draw call, back to front.
#pragma once
#include "Scene.h"

class GlScene
{
public:
    /** Needs an active OpenGL 3.2 context. Returns an error text, or nothing if all is well. */
    juce::String create()
    {
        using namespace juce::gl;

        if (glCreateShader == nullptr || glGenVertexArrays == nullptr)
            return "no OpenGL 3.2 on this screen (" + about() + ")";

        const auto* vertex = R"(#version 150
            in vec2 position; in vec2 uv; in vec4 colour; in float kind;
            uniform vec2 size;
            out vec2 fuv; out vec4 fcolour; flat out int fkind;
            void main() { gl_Position = vec4 (position.x / size.x * 2.0 - 1.0, 1.0 - position.y / size.y * 2.0, 0.0, 1.0);
                          fuv = uv; fcolour = colour; fkind = int (kind + 0.5); })";
        const auto* fragment = R"(#version 150
            in vec2 fuv; in vec4 fcolour; flat in int fkind;
            uniform vec4 background;
            out vec4 result;
            void main() {
                vec4 c = fcolour;
                if (fkind == 1) c.a *= clamp (fuv.y + 0.5 - abs (fuv.x), 0.0, 1.0);                      // line: distance, half width
                else if (fkind == 2) c = mix (c, background, clamp ((fuv.y - 0.55) / 0.45, 0.0, 1.0));   // the front body fades downwards
                else if (fkind == 3) { float r = length (fuv);                                           // halo
                    c.a *= r < 0.12 ? mix (0.55, 0.30, r / 0.12) : 0.30 * clamp ((0.5 - r) / 0.38, 0.0, 1.0); }
                else if (fkind == 4) { float r = length (fuv), px = fwidth (r);                          // dot with a light heart
                    float core = clamp ((0.44 - r) / px + 0.5, 0.0, 1.0);
                    c = vec4 (mix (c.rgb, vec3 (1.0), 0.6 * core), c.a * max (core, 0.35 * clamp ((1.0 - r) / px + 0.5, 0.0, 1.0))); }
                else if (fkind == 5) { vec2 p = abs (fuv); float a = max (p.x, p.y), b = min (p.x, p.y); // star with tapered rays
                    c.a *= clamp ((0.07 - 0.07 * a - 0.93 * b) / 0.9326 / max (fwidth (fuv.x), 1.0e-5) + 0.5, 0.0, 1.0); }
                result = c; })";

        juce::String error;
        auto compile = [&] (GLenum type, const char* source)
        {
            const auto id = glCreateShader (type);
            glShaderSource (id, 1, &source, nullptr);
            glCompileShader (id);
            GLint ok = 0;
            glGetShaderiv (id, GL_COMPILE_STATUS, &ok);
            if (ok == 0) { char log[1024] {}; glGetShaderInfoLog (id, sizeof (log) - 1, nullptr, log); error << log; }
            return id;
        };

        const auto v = compile (GL_VERTEX_SHADER, vertex), f = compile (GL_FRAGMENT_SHADER, fragment);
        program = glCreateProgram();
        glAttachShader (program, v);
        glAttachShader (program, f);
        const char* names[] { "position", "uv", "colour", "kind" };
        for (GLuint i = 0; i < 4; ++i) glBindAttribLocation (program, i, names[i]);
        glLinkProgram (program);
        glDeleteShader (v);
        glDeleteShader (f);
        GLint ok = 0;
        glGetProgramiv (program, GL_LINK_STATUS, &ok);
        if (ok == 0) return "shader: " + error;

        glGenVertexArrays (1, &array);
        glBindVertexArray (array);
        glGenBuffers (2, buffers);
        glBindBuffer (GL_ARRAY_BUFFER, buffers[0]);
        glBindBuffer (GL_ELEMENT_ARRAY_BUFFER, buffers[1]);
        auto attribute = [] (GLuint i, GLint n, GLenum type, GLboolean normal, size_t offset)
        {
            glEnableVertexAttribArray (i);
            glVertexAttribPointer (i, n, type, normal, sizeof (Vertex), reinterpret_cast<void*> (offset));
        };
        attribute (0, 2, GL_FLOAT, GL_FALSE, offsetof (Vertex, x));
        attribute (1, 2, GL_FLOAT, GL_FALSE, offsetof (Vertex, u));
        attribute (2, 4, GL_UNSIGNED_BYTE, GL_TRUE, offsetof (Vertex, rgba));
        attribute (3, 1, GL_FLOAT, GL_FALSE, offsetof (Vertex, kind));
        return {};
    }

    void destroy()
    {
        using namespace juce::gl;
        if (program == 0) return;
        glDeleteProgram (program);
        glDeleteBuffers (2, buffers);
        glDeleteVertexArrays (1, &array);
        program = 0;
    }

    static juce::String about()
    {
        using namespace juce::gl;
        auto text = [] (GLenum e) { const auto* s = glGetString (e); return s != nullptr ? juce::String (reinterpret_cast<const char*> (s)) : juce::String ("?"); };
        return text (GL_RENDERER) + ", " + text (GL_VERSION);
    }

    /** Into whatever framebuffer is bound, w by h pixels. */
    void draw (Scene& s, int w, int h)
    {
        using namespace juce::gl;
        build (s, w, h);
        glViewport (0, 0, w, h);
        glDisable (GL_DEPTH_TEST);
        glDisable (GL_CULL_FACE);
        glDisable (GL_SCISSOR_TEST);
        const auto bg = s.background;
        glClearColor (bg.getFloatRed(), bg.getFloatGreen(), bg.getFloatBlue(), 1.0f);
        glClear (GL_COLOR_BUFFER_BIT);
        glEnable (GL_BLEND);
        glBlendFuncSeparate (GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
        glUseProgram (program);
        glUniform2f (glGetUniformLocation (program, "size"), (float) w, (float) h);
        glUniform4f (glGetUniformLocation (program, "background"), bg.getFloatRed(), bg.getFloatGreen(), bg.getFloatBlue(), 1.0f);
        glBindVertexArray (array);
        glBindBuffer (GL_ARRAY_BUFFER, buffers[0]);
        glBufferData (GL_ARRAY_BUFFER, (GLsizeiptr) (vertices.size() * sizeof (Vertex)), vertices.data(), GL_STREAM_DRAW);
        glBufferData (GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr) (indices.size() * sizeof (juce::uint32)), indices.data(), GL_STREAM_DRAW);
        glDrawElements (GL_TRIANGLES, (GLsizei) indices.size(), GL_UNSIGNED_INT, nullptr);
    }

private:
    struct Vertex { float x, y, u, v; juce::uint8 rgba[4]; float kind; };
    using Pt = juce::Point<float>;

    void add (Pt p, float u, float v, juce::Colour c, float kind)
    {
        vertices.push_back ({ p.x, p.y, u, v, { c.getRed(), c.getGreen(), c.getBlue(), c.getAlpha() }, kind });
    }

    /** Joins the last n pairs of vertices into a strip. */
    void strip (int n)
    {
        const auto first = (juce::uint32) vertices.size() - (juce::uint32) n * 2;
        for (juce::uint32 i = first; i + 3 < (juce::uint32) vertices.size(); i += 2)
            for (juce::uint32 k : { 0u, 1u, 2u, 2u, 1u, 3u }) indices.push_back (i + k);
    }

    void line (const std::vector<Pt>& p, juce::Colour c, float width)
    {
        const int n = (int) p.size();
        const float half = width * 0.5f, reach = half + 1.0f;   // a pixel more, for the soft edge

        for (int i = 0; i < n; ++i)
        {
            auto normal = [&] (int a, int b) { const Pt d = p[(size_t) b] - p[(size_t) a]; const float l = juce::jmax (1.0e-4f, d.getDistanceFromOrigin()); return Pt (-d.y / l, d.x / l); };
            const Pt n1 = normal (juce::jmax (0, i - 1), juce::jmax (1, i)), n2 = normal (juce::jmin (i, n - 2), juce::jmin (i + 1, n - 1));
            Pt m = n1 + n2;
            const float l = juce::jmax (1.0e-3f, m.getDistanceFromOrigin());
            m = m / l;
            const float mitre = juce::jmin (2.0f, 1.0f / juce::jmax (0.05f, m.x * n1.x + m.y * n1.y));
            add (p[(size_t) i] + m * (reach * mitre), reach, half, c, 1);
            add (p[(size_t) i] - m * (reach * mitre), -reach, half, c, 1);
        }
        strip (n);
    }

    void sprite (Pt q, float r, juce::Colour c, float kind)
    {
        const float e = kind > 3.5f ? 1.0f + 1.0f / juce::jmax (1.0f, r) : 1.0f;
        add ({ q.x - r * e, q.y - r * e }, -e, -e, c, kind);  add ({ q.x + r * e, q.y - r * e }, e, -e, c, kind);
        add ({ q.x - r * e, q.y + r * e }, -e, e, c, kind);   add ({ q.x + r * e, q.y + r * e }, e, e, c, kind);
        strip (2);
    }

    void star (Pt q, float r, float alpha, juce::Colour c, float u)
    {
        sprite (q, 22.0f * u, c.withAlpha (alpha), 3);
        sprite (q, r, c.interpolatedWith (juce::Colours::white, 0.7f).withAlpha (alpha), 5);
    }

    void build (Scene& s, int w, int h)
    {
        using namespace juce;
        vertices.clear();
        indices.clear();
        const float u = (float) h / 1080.0f, t = (float) s.frame / 30.0f;
        const Scene::Camera cam { 0.26f * std::sin (t * 0.6f + 0.4f), -0.46f, 3.7f, -0.28f, (float) w, (float) h };
        Pt q;
        float d = 0;

        for (int row = Scene::rows - 1; row >= 0; --row)
        {
            const float age = (float) row / (Scene::rows - 1), fade = (1 - age) * (1 - age);
            const Colour c = age < 0.5f ? s.teal.interpolatedWith (s.violet, age * 2)
                                        : s.violet.interpolatedWith (Colour (0xffff4fd8), age * 2 - 1);
            const Colour body = s.background.interpolatedWith (c, row == 0 ? 0.22f : 0.13f * (1 - age));
            const float kind = row == 0 ? 2.0f : 0.0f;
            points.clear();

            for (int k = 0; k < Scene::points; k += (row == 0 || k + 2 >= Scene::points ? 1 : 2))
            {
                auto p = s.at (row, k);
                cam.project (p, q, d);
                points.push_back (q);
                add (q, 0, q.y / (float) h, body, kind);
                p.y = row == 0 ? -1.6f : -0.68f;
                cam.project (p, q, d);
                add (q, 0, q.y / (float) h, body, kind);
            }
            strip ((int) points.size());

            if (row == 0)
                for (auto [width, alpha] : { std::pair { 34.0f, 0.06f }, { 18.0f, 0.12f }, { 10.0f, 0.25f } })
                    line (points, s.teal.withAlpha (alpha), width * u);

            line (points, row == 0 ? s.teal.brighter (0.8f) : c.withAlpha (0.30f + 0.65f * fade), (row == 0 ? 4.5f : 1.5f + 1.3f * fade) * u);
        }

        for (auto& g : s.glints)
            if (cam.project (s.at (g.row, g.k), q, d))
                star (q, 60.0f * g.size * u / d * 1.3f, std::sin (g.life * MathConstants<float>::pi) * 0.95f, g.warm ? s.amber : s.teal, u);

        for (auto& p : s.dust)
        {
            if (! cam.project (p.pos, q, d)) continue;
            const float alpha = jlimit (0.0f, 1.0f, jmin (1.0f, p.life * 1.4f) * (0.55f + 0.45f * std::sin (p.phase + (float) s.frame * 0.45f)));
            const Colour c = p.warm ? s.amber : s.teal;
            if (p.star) star (q, 34.0f * u / d, alpha, c, u);
            else        sprite (q, (d > 3.0f ? 2.5f : 5.0f) * u, c.withAlpha (alpha), 4);
        }
    }

    std::vector<Vertex> vertices;
    std::vector<juce::uint32> indices;
    std::vector<Pt> points;
    juce::uint32 program = 0, array = 0, buffers[2] {};
};
