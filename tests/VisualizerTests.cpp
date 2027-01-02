// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    v1.18.4: the Standalone's visualizer (gui/Visualizer.h), the wave as a landscape in a window of
    its own.

      - the feed: HEARD's cycle with its empty bins filled, the output locked to the lowest note, the
        scale, silence fading out, note starts counted;
      - the scene: one row a tick, 48 deep; the detail levels; the same input, the same picture; what
        OpenGL draws matches what the software draws;
      - motion safety: pictures of the liveliest factory sounds at eight notes a second, and of a wave
        that jumps every tick, stay under WCAG 2.3.1's general flash limit;
      - the canvas: OpenGL where it starts, the software fallback where it doesn't, the pace;
      - the window: its place kept in Visualizer.txt, never off every screen; F11, Esc and a
        double-click; the close button;
      - the editor: only the Standalone has it, in the "?" menu; the HEARD tap is wanted while it is
        open; SHAPE and SLOW still get every cycle; the audio is bit-identical.

    Build with CMake:  cmake -B build -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target VisualizerTests
    Run the resulting VisualizerTests executable (an X display on Linux); it exits non-zero on failure.
    --write <folder> also saves pictures of both renderers, for review. --every-preset measures the
    flashing of the whole factory bank instead (a few minutes): run it when new presets are added.
*/
#include "plugin/NeonSynthProcessor.h"
#include "gui/NeonSynthEditor.h"
#include "gui/LandscapeScene.h"
#include "gui/UpdateNotice.h"
#include "gui/Visualizer.h"
#include "DesktopWindowSupport.h"
#include "EditorTestSupport.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <limits>
#include <mutex>
#include <numeric>
#include <vector>

using namespace editortest;

namespace
{
    constexpr double rate = 48000.0;
    constexpr int block = 1600;   // one tick of the editor's timer at 48 kHz
    constexpr float twoPi = juce::MathConstants<float>::twoPi;
    juce::File writeTo;
    bool everyPreset = false;

    void save (const juce::Image& image, const juce::String& name)
    {
        if (writeTo == juce::File())
            return;
        const auto file = writeTo.getChildFile (name + ".png");
        file.deleteFile();
        juce::FileOutputStream out (file);
        juce::PNGImageFormat().writeImageToStream (image, out);
    }

    /** The drawing has a thread of its own, slow under the sanitizers: tests wait up to this many
        ticks for a picture, and stop as soon as it is there. */
    constexpr int mostTicks = 1500;

    float peakOf (const VisualizerInput::Cycle& c)
    {
        float peak = 0.0f;
        for (const float v : c)
            peak = juce::jmax (peak, std::abs (v));
        return peak;
    }

    VisualizerInput sine (float level, float phase = 0.0f, int cycles = 1)
    {
        VisualizerInput input;
        for (size_t k = 0; k < input.cycle.size(); ++k)
            input.cycle[k] = level * std::sin (twoPi * ((float) cycles * (float) k / (float) VisualizerInput::points + phase));
        return input;
    }

    juce::Image drawn (LandscapeScene& scene, int w, int h)
    {
        juce::Image image (juce::Image::RGB, w, h, true, juce::SoftwareImageType());
        juce::Graphics g (image);
        scene.drawSoftware (g, w, h);
        return image;
    }

    /** The mean difference of two pictures of one size, 0..255. */
    double difference (const juce::Image& a, const juce::Image& b)
    {
        const juce::Image::BitmapData da (a, juce::Image::BitmapData::readOnly), db (b, juce::Image::BitmapData::readOnly);
        double sum = 0.0;
        for (int y = 0; y < a.getHeight(); ++y)
            for (int x = 0; x < a.getWidth(); ++x)
            {
                const auto p = da.getPixelColour (x, y), q = db.getPixelColour (x, y);
                sum += std::abs (p.getRed() - q.getRed()) + std::abs (p.getGreen() - q.getGreen()) + std::abs (p.getBlue() - q.getBlue());
            }
        return sum / (3.0 * a.getWidth() * a.getHeight());
    }

    //==========================================================================
    void testFeed()
    {
        std::printf ("The feed\n");
        {
            auto feed = std::make_unique<VisualizerFeed>();
            HeardCycle::Frame frame;
            for (size_t k = 0; k < frame.values.size(); ++k)
                frame.values[k] = k % 4 == 0 ? 0.4f * std::sin (twoPi * (float) k / 256.0f) : std::numeric_limits<float>::quiet_NaN();
            VisualizerInput input;
            for (int i = 0; i < 20; ++i)
                input = feed->fromHeard (&frame, i == 3 ? 2 : 0);
            float worst = 0.0f;
            for (size_t k = 0; k < input.cycle.size(); ++k)
                worst = juce::jmax (worst, std::abs (input.cycle[k] - std::sin (twoPi * (float) k / 256.0f)));
            check (worst < 0.01f, "HEARD: empty bins are filled and the cycle fills the picture (worst " + juce::String (worst, 4) + ")");
            check (feed->fromHeard (&frame, 2).noteStarts == 2, "note starts are passed on");

            for (auto& v : frame.values)
                v *= 0.5f;
            for (int i = 0; i < 20; ++i)
                input = feed->fromHeard (&frame, 0);
            check (std::abs (peakOf (input.cycle) - 0.52f) < 0.03f, "a note at half the level is half as high");

            for (int i = 0; i < 3; ++i)
                input = feed->fromHeard (nullptr, 0);
            check (peakOf (input.cycle) > 0.5f, "a low note may take three ticks to complete a cycle");
            for (int i = 0; i < 40; ++i)
                input = feed->fromHeard (nullptr, 0);
            check (peakOf (input.cycle) < 0.001f, "no cycles for longer: the wave fades to a flat line");

            frame.values.fill (std::numeric_limits<float>::quiet_NaN());
            check (std::isfinite (peakOf (feed->fromHeard (&frame, 0).cycle)), "a frame with no value at all does no harm");
            frame.values.fill (std::numeric_limits<float>::infinity());
            feed->fromHeard (&frame, 0);
            for (size_t k = 0; k < frame.values.size(); ++k)
                frame.values[k] = std::sin (twoPi * (float) k / 256.0f);
            for (int i = 0; i < 60; ++i)
                input = feed->fromHeard (&frame, 0);
            check (std::abs (peakOf (input.cycle) - 1.0f) < 0.02f, "nor does an infinite one: the next notes draw as usual");
        }

        {
            // The calming is for waves that keep jumping: one change, a new note, still shows at once.
            auto feed = std::make_unique<VisualizerFeed>();
            HeardCycle::Frame frame;
            frame.values.fill (0.0f);
            for (int i = 0; i < 30; ++i)
                feed->fromHeard (&frame, 0);
            for (size_t k = 0; k < frame.values.size(); ++k)
                frame.values[k] = std::sin (twoPi * (float) k / 256.0f);
            VisualizerInput input;
            for (int i = 0; i < 6; ++i)
                input = feed->fromHeard (&frame, 0);
            check (peakOf (input.cycle) > 0.8f, "a note after silence stands within a fifth of a second (" + juce::String (peakOf (input.cycle), 2) + ")");
        }

        for (const double sr : { 44100.0, 192000.0 })
        {
            auto feed = std::make_unique<VisualizerFeed>();
            auto history = std::make_unique<SignalHistory>();
            const float hz = 110.0f;
            VisualizerInput input;
            float moved = 0.0f;
            juce::int64 n = 0;
            for (int tick = 0; tick < 40; ++tick)
            {
                for (int i = 0; i < (int) (sr / 30.0) + tick % 7; ++i)   // uneven ticks, as a timer gives them
                {
                    const float s = 0.3f * std::sin (twoPi * (float) std::fmod ((double) n++ * hz / sr, 1.0));
                    history->push (&s, 1);
                }
                const auto before = input;
                input = feed->fromOutput (*history, sr, hz, 0);
                if (tick > 20)
                    for (size_t k = 0; k < input.cycle.size(); ++k)
                        moved = juce::jmax (moved, std::abs (input.cycle[k] - before.cycle[k]));
            }
            float worst = 0.0f;
            for (size_t k = 0; k < input.cycle.size(); ++k)
                worst = juce::jmax (worst, std::abs (input.cycle[k] - std::sin (twoPi * (float) k / 256.0f)));
            check (worst < 0.02f && moved < 0.02f, "the output at " + juce::String (sr / 1000.0, 1) + " kHz: one period of the note from its zero crossing, standing still");
        }
        {
            auto feed = std::make_unique<VisualizerFeed>();
            auto history = std::make_unique<SignalHistory>();
            bool finite = true;
            for (const float hz : { 0.0f, 0.001f, 8.0f, 12543.0f, 1.0e9f })
                for (const double sr : { 0.0, 8000.0, 48000.0, 192000.0 })
                {
                    const float s = std::numeric_limits<float>::infinity();
                    history->push (&s, 1);
                    finite = finite && std::isfinite (peakOf (feed->fromOutput (*history, sr, hz, 0).cycle));
                }
            check (finite, "extreme notes, sample rates and samples stay inside the history and finite");
        }
        {
            auto feed = std::make_unique<VisualizerFeed>();
            const auto count = [&feed] (std::array<float, 3> ages) { return feed->countNoteStarts (ages); };
            check (count ({ -1.0f, -1.0f, -1.0f }) == 0 && count ({ 0.01f, 0.02f, -1.0f }) == 2 && count ({ 0.04f, 0.05f, -1.0f }) == 0
                       && count ({ 0.0f, 0.09f, 0.0f }) == 2 && count ({ -1.0f, 0.12f, 0.03f }) == 0,
                   "note starts: a silent voice sounding, or a voice whose age went back");
        }
    }

    //==========================================================================
    void testScene()
    {
        std::printf ("\nThe landscape\n");
        LandscapeScene scene;
        scene.step (sine (1.0f));
        const float front = scene.at (0, 64).y;
        for (int i = 1; i < LandscapeScene::rows; ++i)
            scene.step (sine (0.25f));
        check (front > 0.6f && juce::exactlyEqual (scene.at (LandscapeScene::rows - 1, 64).y, front) && scene.at (0, 64).y < 0.2f,
               "each tick is a row, the newest in front, the oldest 48 back");
        scene.step (sine (0.25f));
        check (scene.at (LandscapeScene::rows - 1, 64).y < 0.2f, "and then it is gone");

        LandscapeScene burst;
        for (int i = 0; i < 5; ++i)
            burst.step (sine (0.0f));
        check (burst.getDust().empty() && burst.getGlints().empty(), "silence: no dust, no glints");
        auto start = sine (0.0f);
        start.noteStarts = 1;
        burst.step (start);
        check ((int) burst.getDust().size() == 36, "a note start throws up dust");
        start.noteStarts = 1000;
        for (int i = 0; i < 100; ++i)
            burst.step (start);
        check ((int) burst.getDust().size() <= LandscapeScene::maxDust, "never more than 700 sparks");

        for (int i = 0; i < 60; ++i)
            scene.step (sine (1.0f, 0.0f, 3));
        const auto dustAt = [&scene] (int detail)
        {
            scene.setDetail (detail);
            return std::pair { (int) scene.getDust().size(), (int) scene.getGlints().size() };
        };
        const auto full = dustAt (3), thin = dustAt (2), none = dustAt (1), bare = dustAt (0);
        check (full.first > 250 && full.second > 0 && thin.first == 250 && thin.second == full.second
                   && none.first == 0 && none.second == full.second && bare.second == 0,
               "less detail: the dust is thinned first, then goes, then the glints");

        LandscapeScene a, b;
        for (int i = 0; i < 50; ++i)
        {
            a.step (sine (0.8f, 0.0f, 2));
            b.step (sine (0.8f, 0.0f, 2));
        }
        check (juce::exactlyEqual (difference (drawn (a, 320, 180), drawn (b, 320, 180)), 0.0), "the same sound draws the same picture");
        for (const auto& [w, h] : { std::pair { 1, 1 }, { 320, 180 }, { 90, 700 }, { 1400, 60 } })
            check (drawn (a, w, h).isValid(), "it draws at " + juce::String (w) + " x " + juce::String (h));
    }

    //==========================================================================
    /** WCAG 2.3.1, general flashes: counts opposing changes of 10% relative luminance at each point,
        and gives the largest share of any third-by-third window that flashes more than three times
        within a second (a quarter is the limit). A point is a tenth of the picture's 1080-line pixels. */
    class FlashMeter
    {
    public:
        static constexpr int w = 192, h = 108, over = 3;
        static constexpr size_t cells = (size_t) w * (size_t) h;

        void add (const juce::Image& picture)   // w * over by h * over
        {
            const juce::Image::BitmapData data (picture, juce::Image::BitmapData::readOnly);
            std::vector<int> turns (cells);
            const bool first = extreme.empty();
            extreme.resize (cells);
            direction.resize (cells);
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                {
                    float sum = 0.0f;
                    for (int dy = 0; dy < over; ++dy)
                        for (int dx = 0; dx < over; ++dx)
                        {
                            const auto c = data.getPixelColour (x * over + dx, y * over + dy);
                            sum += 0.2126f * linear (c.getFloatRed()) + 0.7152f * linear (c.getFloatGreen()) + 0.0722f * linear (c.getFloatBlue());
                        }
                    const float now = sum / (float) (over * over);
                    const auto i = (size_t) y * w + (size_t) x;
                    auto& e = extreme[i];
                    auto& d = direction[i];
                    if (first)
                        e = now;
                    const int step = now - e >= 0.1f ? 1 : now - e <= -0.1f ? -1 : 0;
                    if (step != 0 && step != d)
                        turns[i] = 1;
                    if (step != 0 || (d > 0 && now > e) || (d < 0 && now < e))
                        e = now;
                    if (step != 0)
                        d = step;
                }
            recent.push_back (turns);
            if (recent.size() > 30)
                recent.erase (recent.begin());
            measure();
        }

        double worst() const   { return worstShare; }

    private:
        static float linear (float c)   { return c <= 0.04045f ? c / 12.92f : std::pow ((c + 0.055f) / 1.055f, 2.4f); }

        void measure()
        {
            std::vector<int> sums (((size_t) w + 1) * ((size_t) h + 1));   // an integral image of the points that flash too often
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                {
                    int turns = 0;
                    for (const auto& r : recent)
                        turns += r[(size_t) y * w + (size_t) x];
                    const auto at = [&sums] (int px, int py) -> int& { return sums[(size_t) py * (w + 1) + (size_t) px]; };
                    at (x + 1, y + 1) = (turns > 6 ? 1 : 0) + at (x, y + 1) + at (x + 1, y) - at (x, y);   // a flash is a pair of changes
                }
            constexpr int ww = w / 3, wh = h / 3;
            for (int y = 0; y + wh <= h; ++y)
                for (int x = 0; x + ww <= w; ++x)
                {
                    const auto at = [&sums] (int px, int py) { return sums[(size_t) py * (w + 1) + (size_t) px]; };
                    worstShare = juce::jmax (worstShare, (double) (at (x + ww, y + wh) - at (x, y + wh) - at (x + ww, y) + at (x, y)) / (ww * wh));
                }
        }

        std::vector<float> extreme;
        std::vector<int> direction;
        std::vector<std::vector<int>> recent;
        double worstShare = 0.0;
    };

    /** Plays a factory preset at eight notes a second and draws what the visualizer would show. */
    double flashesOf (int preset, const juce::String& name)
    {
        auto p = std::make_unique<NeonSynthProcessor>();
        p->getMidiLearn().setDefaultFile ({});
        p->setRateAndBufferSizeDetails (rate, block);
        p->prepareToPlay (rate, block);
        p->getPresetManager().loadFactory (preset);
        p->getAPVTS().getParameter ("seqOn")->setValueNotifyingHost (0.0f);   // the notes come from here
        p->setHeardCycleWanted (NeonSynthProcessor::HeardWish::visualizer, true);

        auto feed = std::make_unique<VisualizerFeed>();
        auto history = std::make_unique<SignalHistory>();
        HeardCycle::Frame frame;
        LandscapeScene scene;
        FlashMeter meter;
        juce::AudioBuffer<float> buffer (2, block);
        std::vector<float> left (NeonSynthProcessor::scopeFifoSize), right (left.size());
        const int source = juce::roundToInt (p->getAPVTS().getRawParameterValue ("source")->load());
        int starts = 0;

        for (int tick = 0; tick < 105; ++tick)
        {
            juce::MidiBuffer midi;
            const bool on = tick % 4 == 0;   // 7.5 a second, the nearest whole number of ticks
            const int note = 36 + (tick / 4 * 7) % 36;
            if (on)
                midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) (tick % 8 == 0 ? 127 : 60)), 0);
            if (tick % 4 == 3)
                midi.addEvent (juce::MidiMessage::noteOff (1, note), 0);
            buffer.clear();
            p->processBlock (buffer, midi);

            const int n = p->drainScope (left.data(), right.data(), (int) left.size());
            for (int i = 0; i < n; ++i)
                left[(size_t) i] = 0.5f * (left[(size_t) i] + right[(size_t) i]);
            history->push (left.data(), n);
            const bool fresh = p->readHeardCycle (frame);
            std::array<float, NeonSynthProcessor::numVoices> ages {};
            float lowest = 0.0f;
            for (size_t v = 0; v < ages.size(); ++v)
            {
                const auto& voice = p->getVoiceViews()[v];
                const bool active = voice.active.load();
                const float hz = voice.frequencyHz.load();
                ages[v] = active ? voice.secondsSinceOn.load() : -1.0f;
                if (active && hz > 0.0f && (lowest <= 0.0f || hz < lowest))
                    lowest = hz;
            }
            const int began = feed->countNoteStarts (ages);
            starts += began;
            scene.step (source == 0 || source == 3 ? feed->fromHeard (fresh ? &frame : nullptr, began)
                                                   : feed->fromOutput (*history, rate, lowest, began));
            const auto picture = drawn (scene, FlashMeter::w * FlashMeter::over, FlashMeter::h * FlashMeter::over);
            meter.add (picture);
            if (tick == 70)
                save (picture, "flash-" + name);
        }
        check (starts >= 20, name + ": its notes reach the visualizer (" + juce::String (starts) + ")");
        return meter.worst();
    }

    void testFlashes()
    {
        std::printf ("\nMotion safety (under 25%% of any third-by-third window may flash more than three times a second)\n");
        {
            FlashMeter meter;
            for (int i = 0; i < 40; ++i)
            {
                juce::Image image (juce::Image::RGB, FlashMeter::w * FlashMeter::over, FlashMeter::h * FlashMeter::over, true, juce::SoftwareImageType());
                juce::Graphics g (image);
                g.fillAll (i / 3 % 2 == 0 ? juce::Colours::black : juce::Colours::white);
                meter.add (image);
            }
            check (meter.worst() > 0.99, "the meter itself: a screen blinking five times a second is caught");
        }
        // The worst of the bank when every preset was measured (v1.18.4), 20.6% at most.
       #if JUCE_DEBUG
        std::vector<int> presets { 110 };   // the sanitizer builds are slow, and the pictures the same
       #else
        std::vector<int> presets { 5, 110, 125, 126, 128 };
       #endif
        if (everyPreset)
        {
            presets.resize ((size_t) PresetManager::numFactoryPresets);
            std::iota (presets.begin(), presets.end(), 0);
        }
        for (const int preset : presets)
        {
            const auto name = "Preset " + juce::String (preset);
            const double share = flashesOf (preset, name);
            check (share < 0.25, name + " at 7.5 notes a second: " + juce::String (100.0 * share, 1) + "%");
        }

        // Worse than any patch: a new random wave every tick, at full level, through the feed.
        auto feed = std::make_unique<VisualizerFeed>();
        LandscapeScene scene;
        FlashMeter meter;
        juce::Random random (7);
        for (int tick = 0; tick < 90; ++tick)
        {
            HeardCycle::Frame frame;
            const float a = random.nextFloat() * twoPi, b = random.nextFloat() * twoPi;
            for (size_t k = 0; k < frame.values.size(); ++k)
                frame.values[k] = 0.6f * std::sin (twoPi * (float) k / 256.0f + a) + 0.4f * std::sin (3.0f * twoPi * (float) k / 256.0f + b);
            scene.step (feed->fromHeard (&frame, 1));
            meter.add (drawn (scene, FlashMeter::w * FlashMeter::over, FlashMeter::h * FlashMeter::over));
        }
        check (meter.worst() < 0.25, "a wave that jumps every tick: " + juce::String (100.0 * meter.worst(), 1) + "%");
    }

    //==========================================================================
    /** The landscape, keeping a copy of what OpenGL drew and of the same moment drawn in software. */
    class WatchedScene final : public VisualizerScene
    {
    public:
        struct Seen { std::mutex lock; juce::Image gl, software; int created = 0, destroyed = 0; };

        WatchedScene (std::shared_ptr<Seen> s, juce::String refusal) : seen (std::move (s)), refuse (std::move (refusal)) {}

        void setDetail (int) override                                      {}   // the machine's speed must not change the picture
        void step (const VisualizerInput& input) override                  { scene.step (input); }
        void drawSoftware (juce::Graphics& g, int w, int h) override       { scene.drawSoftware (g, w, h); }
        juce::String createGl() override                                   { const std::scoped_lock l (seen->lock); ++seen->created; return refuse.isNotEmpty() ? refuse : scene.createGl(); }
        void destroyGl() override                                          { const std::scoped_lock l (seen->lock); ++seen->destroyed; scene.destroyGl(); }

        void drawGl (int w, int h) override
        {
            using namespace juce::gl;
            scene.drawGl (w, h);
            std::vector<juce::uint8> pixels ((size_t) w * (size_t) h * 4);
            glPixelStorei (GL_PACK_ALIGNMENT, 1);
            glReadPixels (0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());
            juce::Image image (juce::Image::RGB, w, h, false, juce::SoftwareImageType());
            {
                juce::Image::BitmapData data (image, juce::Image::BitmapData::writeOnly);
                for (int y = 0; y < h; ++y)
                    for (int x = 0; x < w; ++x)
                    {
                        const auto* p = pixels.data() + ((size_t) (h - 1 - y) * (size_t) w + (size_t) x) * 4;
                        data.setPixelColour (x, y, juce::Colour (p[0], p[1], p[2]));
                    }
            }
            const auto software = drawn (scene, w, h);
            const std::scoped_lock l (seen->lock);
            seen->gl = image;
            seen->software = software;
        }

    private:
        LandscapeScene scene;
        std::shared_ptr<Seen> seen;
        juce::String refuse;
    };

    void testCanvas()
    {
        std::printf ("\nThe canvas\n");
        using Engine = VisualizerCanvas::Engine;
        check (VisualizerCanvas::softwareSize (640, 360) == juce::Point<int> (640, 360)
                   && VisualizerCanvas::softwareSize (1920, 1080) == juce::Point<int> (1280, 720)
                   && VisualizerCanvas::softwareSize (3840, 2160) == juce::Point<int> (1280, 720)
                   && VisualizerCanvas::softwareSize (0, 0) == juce::Point<int> (0, 0),
               "software draws at the window's size up to 720 lines, then stretches");

        {
            VisualizerCanvas::Pace pace;
            for (int i = 0; i < 300; ++i) pace.next (1);
            const int steady = pace.detail();
            for (int i = 0; i < 30; ++i) pace.next (2);
            const int slower = pace.detail();
            for (int i = 0; i < 300; ++i) pace.next (1);
            const int back = pace.detail();
            for (int i = 0; i < 30; ++i) pace.next (2);
            for (int i = 0; i < 3000; ++i) pace.next (1);
            check (steady == 3 && slower == 2 && back == 3 && pace.detail() == 2,
                   "late pictures lower the detail, ten calm seconds raise it, and a level that failed twice is not tried again");
            for (int i = 0; i < 300; ++i) pace.next (4);
            check (pace.detail() == 0, "never below nothing but the landscape");
        }

        const auto showUntil = [] (VisualizerCanvas& canvas, const std::function<bool()>& done)
        {
            for (int i = 0; i < mostTicks && ! done(); ++i)
            {
                auto input = sine (0.9f, 0.0f, 2);
                input.noteStarts = i % 10 == 0 ? 1 : 0;
                canvas.push (input);
                pump (20);
            }
        };

        // OpenGL that says no: software, with the reason kept.
        {
            auto seen = std::make_shared<WatchedScene::Seen>();
            VisualizerCanvas canvas (std::make_unique<WatchedScene> (seen, "refused for the test"), Engine::openGL);
            canvas.setBounds (40, 40, 480, 270);
            canvas.addToDesktop (0);
            canvas.setVisible (true);
            showUntil (canvas, [&] { return canvas.getPicturesDrawn() > 5; });
            check (canvas.getEngine() == Engine::software && canvas.getOpenGLProblem().isNotEmpty() && canvas.getPicturesDrawn() > 5
                       && canvas.getSoftwarePicture().isValid(),
                   "OpenGL refused: the software draws instead (" + canvas.getOpenGLProblem() + ")");
        }

        // OpenGL as this machine has it.
        {
            auto seen = std::make_shared<WatchedScene::Seen>();
            {
                VisualizerCanvas canvas (std::make_unique<WatchedScene> (seen, juce::String()), Engine::openGL);
                canvas.setBounds (40, 40, 640, 360);
                canvas.addToDesktop (0);
                canvas.setVisible (true);
                showUntil (canvas, [&] { return canvas.getPicturesDrawn() > 40; });
                check (canvas.getPicturesDrawn() > 5, juce::String ("it draws, with ") + (canvas.getEngine() == Engine::openGL ? "OpenGL" : "software: " + canvas.getOpenGLProblem()));
            }
            if (seen->gl.isValid())
            {
                const double apart = difference (seen->gl, seen->software);
                check (apart < 3.0, "OpenGL and software draw the same picture (mean difference " + juce::String (apart, 2) + " of 255)");
                check (seen->created == seen->destroyed, "what OpenGL made is freed");
                save (seen->gl, "opengl");
                save (seen->software, "software");
            }
            else
                std::printf ("  SKIP  no OpenGL 3.2 here: its picture is not compared\n");
        }
    }

    //==========================================================================
    using Bounds = juce::Rectangle<int>;

    void testPlace (const juce::File& dir)
    {
        std::printf ("\nThe window's place\n");
        const juce::Array<Bounds> two { Bounds (0, 0, 1920, 1040), Bounds (1920, 0, 1280, 720) }, one { Bounds (0, 0, 1920, 1040) };
        const Bounds onSecond (2000, 100, 960, 540);
        check (VisualizerWindow::reachableBounds (onSecond, two) == onSecond, "a place on the second screen is kept");
        const auto moved = VisualizerWindow::reachableBounds (onSecond, one);
        check (one[0].contains (moved) && moved.getWidth() == 960 && moved.getHeight() == 540, "without that screen: the same size, on the main one");
        check (one[0].contains (VisualizerWindow::reachableBounds ({}, one)), "no saved place: centred on the main screen");
        check (one[0].contains (VisualizerWindow::reachableBounds ({ 5000, 5000, 9000, 9000 }, one)), "too large as well: made to fit");
        const Bounds partly (-880, 200, 960, 540);
        check (VisualizerWindow::reachableBounds (partly, one) == partly, "partly off the edge, its title bar in reach: left alone");
        check (one[0].contains (VisualizerWindow::reachableBounds ({ 100, 5, 960, 540 }, one)), "its title bar above the screen: moved");
        check (! VisualizerWindow::reachableBounds ({}, {}).isEmpty(), "no screens at all: still a size");

        check (VisualizerWindow::parseBounds ("window: -1200 30 960 540\n") == Bounds (-1200, 30, 960, 540), "the file's line is read");
        for (const auto* bad : { "", "window:", "window: 1 2 3", "window: 1 2 3 4 5", "window: a b c d", "window: 1 2 0 4", "window: 1 2 -3 4",
                                 "window: 99999999999 2 3 4", "place: 1 2 3 4" })
            if (! VisualizerWindow::parseBounds (bad).isEmpty())
                check (false, "refused: \"" + juce::String (bad) + "\"");

        juce::LookAndFeel_V4 look;
        const auto file = dir.getChildFile (VisualizerWindow::fileName);
        file.deleteFile();
        const auto make = [&] { return std::make_unique<VisualizerWindow> (std::make_unique<LandscapeScene>(), VisualizerCanvas::Engine::software, look, dir); };
        {
            auto w = make();
            w->setBounds (120, 140, 640, 360);
            pump (50);
        }
        check (file.loadFileAsString() == "window: 120 140 640 360\n", "closing writes Visualizer.txt (" + file.loadFileAsString().trim() + ")");
        check (make()->getBounds() == Bounds (120, 140, 640, 360), "and the next window opens there");
        file.replaceWithText (juce::String::repeatedString ("x", 100000));
        check (make()->getWidth() >= VisualizerWindow::minWidth, "a damaged file: the default place");
    }

    void testWindow (const juce::File& dir)
    {
        std::printf ("\nFull screen\n");
        juce::LookAndFeel_V4 look;
        dir.getChildFile (VisualizerWindow::fileName).deleteFile();
        auto window = std::make_unique<VisualizerWindow> (std::make_unique<LandscapeScene>(), VisualizerCanvas::Engine::software, look, dir);
        auto& canvas = window->getCanvas();
        const auto run = [&] (int ticks)
        {
            for (int i = 0; i < ticks; ++i)
            {
                window->tick (sine (0.8f));
                pump (10);
            }
        };
        const auto draws = [&]
        {
            const int before = canvas.getPicturesDrawn();
            for (int i = 0; i < mostTicks && canvas.getPicturesDrawn() == before; ++i)
                run (1);
            return canvas.getPicturesDrawn() > before;
        };
        const bool drew = draws();
        run (10);
        const auto home = window->getBounds();
        const auto screen = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->logicalBounds.getSmallestIntegerContainer();
        check (window->isVisible() && window->isUsingNativeTitleBar() && window->isResizable() && ! window->isFullScreenMode(), "it opens as an ordinary window that can be resized");
        check (canvas.getTooltip().contains ("F11") && canvas.getTooltip().contains ("Esc"), "its hint names the keys");
        check (drew && canvas.getParentComponent() == window.get(), "and draws");

        window->keyPressed (juce::KeyPress (juce::KeyPress::F11Key));
        run (10);
        auto& filler = window->getShownWindow();
        check (window->isFullScreenMode() && &filler != window.get() && ! window->isVisible() && filler.getScreenBounds() == screen
                   && canvas.getParentComponent() == &filler && canvas.getScreenBounds() == screen,
               "F11: a window without borders fills the screen, the canvas in it");
        check (filler.getPeer() != nullptr && (filler.getPeer()->getStyleFlags() & juce::ComponentPeer::windowHasTitleBar) == 0
                   && juce::Desktop::getInstance().getKioskModeComponent() == nullptr && ! filler.isAlwaysOnTop(),
               "not kiosk mode, which ends when another program is clicked, and not on top of everything");
        check (! juce::Desktop::isScreenSaverEnabled(), "the screen saver waits");
        check (draws(), "it goes on drawing");
        run (60);
        check (canvas.getMouseCursor() == juce::MouseCursor (juce::MouseCursor::NoCursor), "a pointer left alone disappears");

        filler.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey));
        run (5);
        check (! window->isFullScreenMode() && window->isVisible() && window->getBounds() == home && canvas.getParentComponent() == window.get()
                   && canvas.getMouseCursor() == juce::MouseCursor (juce::MouseCursor::NormalCursor) && juce::Desktop::isScreenSaverEnabled(),
               "Esc: the window again, where it was");
        window->keyPressed (juce::KeyPress (juce::KeyPress::escapeKey));
        run (3);
        check (! window->isFullScreenMode(), "Esc in the window does nothing");

        canvas.onDoubleClick();
        run (3);
        const bool there = window->isFullScreenMode();
        canvas.onDoubleClick();
        run (3);
        check (there && ! window->isFullScreenMode(), "a double-click does the same, both ways");

        int closes = 0;
        window->onClose = [&closes] { ++closes; };
        window->closeButtonPressed();
        window->setFullScreenMode (true);
        window->getShownWindow().userTriedToCloseWindow();
        check (closes == 2, "the close button, and Alt+F4 in full screen, ask to close");
        window.reset();   // while full screen
        check (juce::Desktop::isScreenSaverEnabled() && VisualizerWindow::parseBounds (dir.getChildFile (VisualizerWindow::fileName).loadFileAsString()) == home,
               "closed while full screen: the window's own place is what is kept");
    }

    /** The same moves with OpenGL, which holds on to the window it draws in. */
    void testWindowWithOpenGL()
    {
        std::printf ("\nFull screen with OpenGL\n");
        juce::LookAndFeel_V4 look;
        VisualizerWindow window (std::make_unique<LandscapeScene>(), VisualizerCanvas::Engine::openGL, look, juce::File());
        const auto& canvas = window.getCanvas();
        const auto draws = [&]
        {
            const int before = canvas.getPicturesDrawn();
            for (int i = 0; i < mostTicks && canvas.getPicturesDrawn() < before + 3; ++i)
            {
                window.tick (sine (0.8f));
                pump (20);
            }
            return canvas.getPicturesDrawn() >= before + 3;
        };
        bool drew = draws();
        const auto engine = canvas.getEngine();
        for (int i = 0; i < 6; ++i)
        {
            window.setFullScreenMode (i % 2 == 0);
            drew = draws() && drew;
            // The window left behind and shown again gets an Expose: v1.18.4's first build crashed here.
            window.getShownWindow().repaint();
            pump (100);
        }
        check (drew && canvas.getEngine() == engine,
               juce::String ("it draws after each move, still with ") + (engine == VisualizerCanvas::Engine::openGL ? "OpenGL" : "software"));
    }

    //==========================================================================
    std::unique_ptr<NeonSynthProcessor> makeProcessor (bool standalone)
    {
        juce::AudioProcessor::setTypeOfNextNewPlugin (standalone ? juce::AudioProcessor::wrapperType_Standalone : juce::AudioProcessor::wrapperType_VST3);
        auto p = std::make_unique<NeonSynthProcessor>();
        juce::AudioProcessor::setTypeOfNextNewPlugin (juce::AudioProcessor::wrapperType_Undefined);
        p->getMidiLearn().setDefaultFile ({});
        p->setRateAndBufferSizeDetails (rate, block);
        p->prepareToPlay (rate, block);
        return p;
    }

    /** Plays a chord for `ticks` blocks, letting the editor's timer run between them. */
    std::vector<float> play (NeonSynthProcessor& p, int ticks, bool pumping)
    {
        std::vector<float> out;
        juce::AudioBuffer<float> buffer (2, block);
        for (int i = 0; i < ticks; ++i)
        {
            juce::MidiBuffer midi;
            if (i == 0)
                for (const int note : { 45, 52, 60 })
                    midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 5);
            buffer.clear();
            p.processBlock (buffer, midi);
            for (int c = 0; c < 2; ++c)
                out.insert (out.end(), buffer.getReadPointer (c), buffer.getReadPointer (c) + block);
            if (pumping)
                pump (34);
        }
        return out;
    }

    void testEditor (const juce::File& dir)
    {
        std::printf ("\nThe editor\n");
        UpdateNotice::defaultSettingsFolder = dir;
        UpdateNotice::defaultFetch = [] (const std::function<bool()>&) -> std::optional<juce::String> { return std::nullopt; };   // never online
        Visualizer::settingsFolder = dir;
        Visualizer::firstEngine = VisualizerCanvas::Engine::software;
        auto& desktop = juce::Desktop::getInstance();
        {
            auto plugin = makeProcessor (false);
            std::unique_ptr<juce::AudioProcessorEditor> editor (plugin->createEditorAndMakeActive());
            auto* ed = dynamic_cast<NeonSynthEditor*> (editor.get());
            const int windows = desktop.getNumComponents();
            if (ed != nullptr)
                ed->helpMenuItemChosen (NeonSynthEditor::helpVisualizer);
            pump (100);
            check (ed != nullptr && ed->getVisualizer() == nullptr && desktop.getNumComponents() == windows && ed->createHelpMenu().getNumItems() == 1,
                   "a plug-in has no visualizer, no menu entry, and can't open one");
        }

        auto p = makeProcessor (true);
        std::unique_ptr<juce::AudioProcessorEditor> editor (p->createEditorAndMakeActive());
        auto* ed = dynamic_cast<NeonSynthEditor*> (editor.get());
        auto* visualizer = ed != nullptr ? ed->getVisualizer() : nullptr;
        check (visualizer != nullptr && ! visualizer->isOpen(), "the Standalone has one, closed at start");
        if (visualizer == nullptr)
            return;

        // The tap is wanted while it is open, with SHAPE hidden or not.
        auto* source = p->getAPVTS().getParameter ("source");
        source->setValueNotifyingHost (source->convertTo0to1 (1.0f));   // Sample: SHAPE hidden
        pump();
        check (! p->isHeardCycleWanted(), "closed, SHAPE hidden: no tap");
        ed->helpMenuItemChosen (NeonSynthEditor::helpVisualizer);
        auto* window = visualizer->getWindow();
        check (visualizer->isOpen() && window != nullptr && p->isHeardCycleWanted(), "\"Open the visualizer\" opens the window and asks for the tap");
        ed->helpMenuItemChosen (NeonSynthEditor::helpVisualizer);
        check (visualizer->getWindow() == window, "chosen again: the same window, brought to the front");
        source->setValueNotifyingHost (0.0f);
        pump();

        // One reader: SHAPE and SLOW get the cycles as before.
        play (*p, 20, true);
        auto* shape = dynamic_cast<ShapeView*> (find (*ed, "shapeView"));
        check (shape != nullptr && shape->isHeardShown(), "SHAPE still shows HEARD with the window open");
        for (int i = 0; i < mostTicks && window->getCanvas().getPicturesDrawn() <= 5; ++i)
            pump (20);   // the editor's timer runs in here
        check (window->getCanvas().getPicturesDrawn() > 5, "the window draws what is played");
        save (window->getCanvas().getSoftwarePicture(), "in-the-editor");

        window->closeButtonPressed();
        for (int i = 0; i < mostTicks && visualizer->isOpen(); ++i)
            pump (20);
        check (! visualizer->isOpen(), "the close button closes it");
        source->setValueNotifyingHost (source->convertTo0to1 (1.0f));
        pump();
        check (! p->isHeardCycleWanted(), "and the tap is no longer wanted");

        visualizer->open();
        const int windows = desktop.getNumComponents();
        editor.reset();
        check (desktop.getNumComponents() < windows && ! p->isHeardCycleWanted(), "it goes with the editor");

        // The audio, with the window open and without an editor at all.
        std::vector<float> with, without;
        {
            auto open = makeProcessor (true);
            std::unique_ptr<juce::AudioProcessorEditor> e (open->createEditorAndMakeActive());
            if (const auto* standalone = dynamic_cast<NeonSynthEditor*> (e.get()))
                standalone->getVisualizer()->open();
            pump (100);
            with = play (*open, 20, true);
        }
        {
            auto closed = makeProcessor (true);
            without = play (*closed, 20, false);
        }
        check (with.size() == without.size() && std::memcmp (with.data(), without.data(), with.size() * sizeof (float)) == 0
                   && *std::max_element (with.begin(), with.end()) > 0.01f,
               "the audio is bit-identical with the window open");
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;
    desktoptest::ignoreXErrorsLikeAJuceApplication();
    if (argc == 3 && juce::String (argv[1]) == "--write")
        writeTo = juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]);
    const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("NeonSynthVisualizer", "");
    dir.createDirectory();

    if (argc == 2 && juce::String (argv[1]) == "--every-preset")
    {
        everyPreset = true;
        testFlashes();
        dir.deleteRecursively();
        return finish();
    }

    testFeed();
    testScene();
    testFlashes();
    testCanvas();
    testPlace (dir);
    testWindow (dir);
    testWindowWithOpenGL();
    testEditor (dir);

    dir.deleteRecursively();
    return finish();
}
