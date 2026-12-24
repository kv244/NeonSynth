// Speed test for the visualizer planned for v1.18.4: how fast does the approved 3D scene draw on
// this PC, in a real window, full screen? About a minute, no sound; the result is a text file on
// the desktop. Not part of NeonSynth and never installed with it.
//
//   NeonSynth-SpeedTest2            a small window to drag to the screen to test, then Start
//   NeonSynth-SpeedTest2 --auto     no questions: test the main screen, print the result, quit
//   ... --auto --short             the same in a few seconds (for the build machine)

#include "GlScene.h"
#include <atomic>
#include <mutex>

#if JUCE_WINDOWS
 #define WIN32_LEAN_AND_MEAN
 #define NOMINMAX
 #include <windows.h>
#endif

using namespace juce;

namespace
{
constexpr double ticksPerSecond = 30.0;   // the editor's own timer rate
double nowMs() { return Time::getMillisecondCounterHiRes(); }

/** One cycle per tick out of a C4 one-shot, as HEARD would show it. */
struct Sound
{
    Sound (const void* data, int size)
    {
        FlacAudioFormat flac;
        std::unique_ptr<AudioFormatReader> reader (flac.createReaderFor (new MemoryInputStream (data, (size_t) size, false), true));

        if (reader == nullptr)
            return;

        AudioBuffer<float> b ((int) reader->numChannels, (int) reader->lengthInSamples);
        reader->read (&b, 0, b.getNumSamples(), 0, true, true);
        const double period = reader->sampleRate / 261.6256;
        const float gain = 1.0f / jmax (0.001f, b.getMagnitude (0, b.getNumSamples()));
        const float* s = b.getReadPointer (0);

        for (int tick = 0;; ++tick)
        {
            const double start = std::floor (tick / ticksPerSecond * reader->sampleRate / period) * period;

            if (start + period + 1 >= b.getNumSamples())
                break;

            Scene::Cycle c;

            for (int k = 0; k < Scene::points; ++k)
            {
                const double pos = start + period * k / Scene::points;
                const int i = (int) pos;
                c[(size_t) k] = (s[i] + (s[i + 1] - s[i]) * (float) (pos - i)) * gain;
            }

            cycles.push_back (c);
        }
    }

    std::vector<Scene::Cycle> cycles;
};

struct Times
{
    std::vector<double> ms;

    double at (double quantile) const
    {
        if (ms.empty()) return 0;
        auto s = ms;
        std::sort (s.begin(), s.end());
        return s[jmin (s.size() - 1, (size_t) ((double) s.size() * quantile))];
    }

    String summary() const
    {
        return ms.empty() ? String ("no frames")
                          : String (at (0.5), 1) + " median, " + String (at (0.95), 1) + " p95, " + String (at (1.0), 1) + " max";
    }
};

String graphicsCards()
{
    StringArray names;
   #if JUCE_WINDOWS
    DISPLAY_DEVICEW d {};
    d.cb = sizeof (d);
    for (DWORD i = 0; EnumDisplayDevicesW (nullptr, i, &d, 0); ++i)
        if ((d.StateFlags & DISPLAY_DEVICE_ATTACHED_TO_DESKTOP) != 0)
            names.addIfNotAlreadyThere (String (d.DeviceString));
   #endif
    return names.isEmpty() ? String ("not known") : names.joinIntoString (", ");
}

/** The software scene, drawn on a thread of its own; the window only shows the finished picture. */
class Painter final : private Thread
{
public:
    Painter (Scene& s, int width, int height) : Thread ("Scene painter"), scene (s), w (width), h (height) { startThread(); }
    ~Painter() override { signalThreadShouldExit(); wake.signal(); stopThread (4000); }

    std::function<void()> prepare;   // moves the scene on; called on this thread, set before the first request

    /** Asks for the next picture. False if the last one is still being drawn. */
    bool request()
    {
        if (busy.exchange (true)) return false;
        wake.signal();
        return true;
    }

    Image latest()       { const std::scoped_lock l (lock); return picture; }
    Times takeTimes()    { const std::scoped_lock l (lock); return std::exchange (times, {}); }
    int finished() const { return count; }

private:
    void run() override
    {
        while (! threadShouldExit())
        {
            wake.wait (-1);
            if (threadShouldExit()) break;
            prepare();
            const double t0 = nowMs();
            Image next (Image::RGB, w, h, false, SoftwareImageType());   // a new one each time: the window may still hold the last
            { Graphics g (next); scene.draw (g, w, h); }
            {
                const std::scoped_lock l (lock);
                picture = next;
                times.ms.push_back (nowMs() - t0);
            }
            ++count;
            busy = false;
        }
    }

    Scene& scene;
    const int w, h;
    WaitableEvent wake;
    std::mutex lock;
    Image picture;
    Times times;
    std::atomic<bool> busy { false };
    std::atomic<int> count { 0 };
};

/** The scene drawn by the graphics chip, on JUCE's own OpenGL thread. */
class GlPainter final : private OpenGLRenderer
{
public:
    struct Result { Times processor, whole, gaps; int freeFrames = 0; double freeMs = 0; String about, error; };

    /** bigW by bigH: draw at that size off screen, then show it scaled. 0: straight to the screen. */
    GlPainter (Component& c, Scene& s, int width, int height, int bigW, int bigH, double warmUp, std::function<void()> prepareScene)
        : scene (s), prepare (std::move (prepareScene)), w (width), h (height), bw (bigW), bh (bigH), warmUpMs (warmUp), start (nowMs())
    {
        context.setPreferredVersion ({ 3, 2 });
        context.setRenderer (this);
        context.setComponentPaintingEnabled (false);
        context.setContinuousRepainting (false);
        context.attachTo (c);
    }

    ~GlPainter() override { context.detach(); }

    void request()     { context.triggerRepaint(); }
    void runFree()     { freeRunning = true; context.setContinuousRepainting (true); }
    Result take()      { const std::scoped_lock l (lock); return result; }

private:
    void newOpenGLContextCreated() override
    {
        const auto error = gl.create();
        const std::scoped_lock l (lock);
        result.about = GlScene::about();
        result.error = error;
        usable = error.isEmpty();
        if (! usable || bw == 0) return;

        using namespace juce::gl;
        glGenFramebuffers (1, &frameBuffer);
        glGenRenderbuffers (1, &colourBuffer);
        glBindRenderbuffer (GL_RENDERBUFFER, colourBuffer);
        glRenderbufferStorage (GL_RENDERBUFFER, GL_RGBA8, bw, bh);
        glBindFramebuffer (GL_FRAMEBUFFER, frameBuffer);
        glFramebufferRenderbuffer (GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, colourBuffer);
        if (glCheckFramebufferStatus (GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        {
            result.error = "the graphics chip refused a picture of this size";
            usable = false;
        }
        glBindFramebuffer (GL_FRAMEBUFFER, 0);
    }

    void renderOpenGL() override
    {
        using namespace juce::gl;
        if (! usable) return;

        const bool isFree = freeRunning;
        if (isFree != wasFree) { context.setSwapInterval (isFree ? 0 : 1); wasFree = isFree; freeStart = nowMs(); }

        prepare();
        const double t0 = nowMs();
        GLint screen = 0;
        glGetIntegerv (GL_FRAMEBUFFER_BINDING, &screen);

        if (bw > 0)
        {
            glBindFramebuffer (GL_FRAMEBUFFER, frameBuffer);
            gl.draw (scene, bw, bh);
            glBindFramebuffer (GL_READ_FRAMEBUFFER, frameBuffer);
            glBindFramebuffer (GL_DRAW_FRAMEBUFFER, (GLuint) screen);
            glBlitFramebuffer (0, 0, bw, bh, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_LINEAR);
            glBindFramebuffer (GL_FRAMEBUFFER, (GLuint) screen);
        }
        else
            gl.draw (scene, w, h);

        const double t1 = nowMs();
        glFinish();   // waits for the chip, so the time is the whole picture's
        const double t2 = nowMs();

        const std::scoped_lock l (lock);
        if (glGetError() != GL_NO_ERROR && result.error.isEmpty()) result.error = "OpenGL reported an error while drawing";
        if (isFree) { ++result.freeFrames; result.freeMs = t2 - freeStart; }
        else if (t2 - start > warmUpMs)
        {
            result.processor.ms.push_back (t1 - t0);
            result.whole.ms.push_back (t2 - t0);
            if (lastStart > 0) result.gaps.ms.push_back (t0 - lastStart);
        }
        lastStart = t0;
    }

    void openGLContextClosing() override
    {
        using namespace juce::gl;
        gl.destroy();
        if (frameBuffer != 0) { glDeleteFramebuffers (1, &frameBuffer); glDeleteRenderbuffers (1, &colourBuffer); }
    }

    OpenGLContext context;
    GlScene gl;
    Scene& scene;
    std::function<void()> prepare;
    const int w, h, bw, bh;
    const double warmUpMs, start;
    std::mutex lock;
    Result result;
    std::atomic<bool> freeRunning { false };
    bool wasFree = false, usable = false;
    double lastStart = 0, freeStart = 0;
    GLuint frameBuffer = 0, colourBuffer = 0;
};

/** The full-screen window: runs each way of drawing in turn and collects the times. */
class TestScreen final : public Component
{
public:
    TestScreen (juce::Rectangle<int> area, bool shortRun, std::function<void (String)> whenDone)
        : done (std::move (whenDone)), pacedMs (shortRun ? 1500 : 13000), freeMs (shortRun ? 700 : 5000), warmUpMs (shortRun ? 300 : 1000)
    {
        sounds.emplace_back (BinaryData::_126probabilityacidstormC4_flac, BinaryData::_126probabilityacidstormC4_flacSize);
        sounds.emplace_back (BinaryData::_133pressurebeastC4_flac, BinaryData::_133pressurebeastC4_flacSize);

        setOpaque (true);
        setWantsKeyboardFocus (true);
        setMouseCursor (MouseCursor::NoCursor);
        setBounds (area);
        addToDesktop (ComponentPeer::windowAppearsOnTaskbar);
        setBounds (area);
        setVisible (true);
        toFront (true);

        const auto* display = Desktop::getInstance().getDisplays().getDisplayForRect (area);
        scale = display != nullptr ? display->scale : 1.0;
        width = display != nullptr ? display->physicalBounds.getWidth() : area.getWidth();
        height = display != nullptr ? display->physicalBounds.getHeight() : area.getHeight();

        report << "NeonSynth visualizer speed test 2, " << Time::getCurrentTime().toString (true, true) << newLine
               << "Screen: " << width << " x " << height << " pixels, scaling " << roundToInt (scale * 100) << "%";
        if (display != nullptr && display->verticalFrequencyHz.has_value())
            report << ", " << String (*display->verticalFrequencyHz, 1) << " Hz";
        report << newLine
               << "PC: " << SystemStats::getCpuModel().trim() << ", " << SystemStats::getNumPhysicalCpus() << " cores ("
               << SystemStats::getNumCpus() << " threads), " << SystemStats::getOperatingSystemName() << newLine
               << "Graphics: " << graphicsCards() << newLine
               << "Goal: a new picture every 33.3 ms. All times are in ms." << newLine;

        const auto engines = getPeer()->getAvailableRenderingEngines();
        report << "Drawing engine JUCE starts with: " << engines[getPeer()->getCurrentRenderingEngine()] << newLine;

        ways.push_back ({ "OpenGL, at the screen's own size", Way::openGL, 0, 0 });
        ways.push_back ({ "OpenGL, at 4K (3840 x 2160), shown smaller", Way::openGL, 3840, 2160 });
        ways.push_back ({ "Software on a background thread, at 720 lines, stretched to the screen", Way::software, roundToInt (720.0 * width / height), 720 });

        MessageManager::callAsync ([safe = SafePointer<TestScreen> (this)] { if (safe != nullptr) safe->startWay (0); });
    }

    ~TestScreen() override { vblank = {}; glPainter.reset(); painter.reset(); }

    void paint (Graphics& g) override
    {
        const double t0 = nowMs();
        {
            const Graphics::ScopedSaveState state (g);
            g.addTransform (AffineTransform::scale ((float) (1.0 / scale)));   // real pixels, whatever the scaling

            g.fillAll (Colours::black);
            if (painter != nullptr)
                if (const auto picture = painter->latest(); picture.isValid())
                    g.drawImage (picture, juce::Rectangle<int> (width, height).toFloat());
        }

        if (! running || painter == nullptr)
            return;

        const double t1 = nowMs();
        const bool isPaced = ! freeRunning;

        if (t1 - wayStart > warmUpMs)
        {
            if (isPaced)
            {
                if (lastPaint > 0) gaps.ms.push_back (t0 - lastPaint);
            }
            else
                ++freeFrames;
        }

        lastPaint = t0;

        // Runs once the window has finished with this picture, so it includes the copy to the screen.
        MessageManager::callAsync ([safe = SafePointer<TestScreen> (this), t0, isPaced]
        {
            if (safe == nullptr || ! safe->running) return;
            const double t = nowMs();
            if (isPaced && t - safe->wayStart > safe->warmUpMs) safe->whole.ms.push_back (t - t0);
        });
    }

    bool keyPressed (const KeyPress& key) override
    {
        if (key != KeyPress::escapeKey) return false;
        finish ("Stopped with Esc before the end.");
        return true;
    }

private:
    struct Way { String name; enum Kind { openGL, software } kind; int w, h; };

    void startWay (size_t index)
    {
        way = index;
        glPainter.reset();
        painter.reset();
        scene.reset();
        ticksDone = 0;
        whole = gaps = {};
        freeFrames = lastFinished = 0;
        lastPaint = 0;
        freeRunning = false;

        wayStart = nextDue = nowMs();   // before the painters start: they read it

        if (ways[way].kind == Way::openGL)
            glPainter = std::make_unique<GlPainter> (*this, scene, width, height, ways[way].w, ways[way].h, warmUpMs, [this] { catchUp(); });
        else
        {
            painter = std::make_unique<Painter> (scene, ways[way].w, ways[way].h);
            painter->prepare = [this] { catchUp(); };
        }

        running = true;
        vblank = VBlankAttachment (this, [this] { onVBlank(); });
    }

    /** Moves the scene to where the clock says it is, so it never runs faster than 30 ticks a second. */
    void catchUp()
    {
        const int due = (int) ((nowMs() - wayStart) * ticksPerSecond / 1000.0);

        for (int n = 0; ticksDone <= due; ++n)
        {
            if (n < Scene::rows)
            {
                const auto& a = sounds[0].cycles;
                const auto& b = sounds[1].cycles;
                const int t = ticksDone % (int) (a.size() + b.size());
                scene.step (t < (int) a.size() ? a[(size_t) t] : b[(size_t) t - a.size()]);
            }
            ++ticksDone;
        }
    }

    /** Draws once more: right here, or on the background thread. */
    void next()
    {
        if (painter != nullptr)   painter->request();
        if (glPainter != nullptr) glPainter->request();
    }

    void onVBlank()
    {
        const double t = nowMs();

        if (painter != nullptr && painter->finished() != lastFinished)
        {
            lastFinished = painter->finished();
            repaint();
        }

        if (! freeRunning && t - wayStart > pacedMs)
        {
            paced = painter != nullptr ? painter->takeTimes() : Times {};
            freeRunning = true;
            freeStart = t;
            if (glPainter != nullptr) glPainter->runFree();
            next();
        }
        else if (freeRunning && t - freeStart > freeMs)
        {
            MessageManager::callAsync ([safe = SafePointer<TestScreen> (this)] { if (safe != nullptr && safe->running) safe->endWay(); });
            return;
        }

        if (freeRunning)
        {
            if (painter != nullptr) next();
        }
        else if (t >= nextDue)
        {
            next();
            nextDue += 1000.0 / ticksPerSecond;
            if (nextDue < t) nextDue = t;
        }
    }

    void endWay()
    {
        running = false;
        vblank = {};

        double freeSeconds = (nowMs() - freeStart) / 1000.0;
        report << newLine << (int) way + 1 << ". " << ways[way].name << newLine;
        bool worked = true;

        if (glPainter != nullptr)
        {
            const auto r = glPainter->take();
            gaps = r.gaps;
            freeFrames = r.freeFrames;
            freeSeconds = r.freeMs / 1000.0;
            report << "   " << (r.about.isEmpty() ? String ("OpenGL did not start") : r.about) << newLine;
            if (r.error.isNotEmpty()) report << "   Problem: " << r.error << newLine;
            worked = ! r.whole.ms.empty();
            if (worked)
                report << "   Processor's part:       " << r.processor.summary() << newLine
                       << "   Until the picture is done: " << r.whole.summary() << newLine;
        }
        else
            report << "   Drawing on the thread:  " << paced.summary() << newLine
                   << "   Window thread in all:   " << whole.summary() << newLine;

        int late = 0;
        double shown = 0;
        for (double gap : gaps.ms) { late += gap > 50.0 ? 1 : 0; shown += gap; }

        if (worked)
            report << "   Between two pictures:   " << gaps.summary() << newLine
                   << "   Pictures a second:      " << String (shown > 0 ? 1000.0 * (double) gaps.ms.size() / shown : 0.0, 1) << " (goal 30), late by half a picture or more: "
                   << late << " of " << (int) gaps.ms.size() << newLine
                   << "   As fast as it can:      " << String (freeSeconds > 0 ? freeFrames / freeSeconds : 0.0, 1) << " a second" << newLine;

        if (way + 1 < ways.size()) startWay (way + 1);
        else                       finish ("Finished.");
    }

    void finish (const String& last)
    {
        running = false;
        vblank = {};
        glPainter.reset();
        painter.reset();
        report << newLine << last << newLine;
        if (done) MessageManager::callAsync ([f = std::exchange (done, nullptr), text = report] { f (text); });
    }

    std::function<void (String)> done;
    const double pacedMs, freeMs, warmUpMs;
    std::vector<Sound> sounds;
    std::vector<Way> ways;
    Scene scene;
    std::unique_ptr<Painter> painter;
    std::unique_ptr<GlPainter> glPainter;
    VBlankAttachment vblank;
    Times whole, gaps, paced;
    String report;
    double scale = 1.0, wayStart = 0, nextDue = 0, freeStart = 0, lastPaint = 0;
    int width = 0, height = 0, ticksDone = 0, freeFrames = 0, lastFinished = 0;
    size_t way = 0;
    bool running = false, freeRunning = false;
};

/** The small window before and after the test. */
class Panel final : public Component
{
public:
    std::function<void()> onMain, onShowFile;

    Panel()
    {
        setSize (620, 330);
        addAndMakeVisible (main);
        addChildComponent (showFile);
        main.onClick = [this] { onMain(); };
        showFile.onClick = [this] { onShowFile(); };
        text = "Drag this window to the screen or projector you want to test, then press Start.\n\n"
               "The 3D scene fills that screen for about a minute, without sound. Please leave the mouse and keyboard alone "
               "until this window comes back. Esc stops it.\n\n"
               "It shows bright moving lights and sparkles. Don't run it if flashing light affects you.";
    }

    void showResult (const String& s)
    {
        text = s;
        main.setButtonText ("Close");
        showFile.setVisible (true);
        repaint();
    }

    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff10131f));
        g.setColour (Colours::white);
        g.setFont (FontOptions (17.0f));
        g.drawFittedText (text, getLocalBounds().reduced (24).withTrimmedBottom (54), Justification::topLeft, 14, 1.0f);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (24).removeFromBottom (40);
        main.setBounds (r.removeFromRight (150));
        r.removeFromRight (12);
        showFile.setBounds (r.removeFromRight (170));
    }

private:
    String text;
    TextButton main { "Start" }, showFile { "Show the file" };
};

struct PanelWindow final : public DocumentWindow
{
    PanelWindow() : DocumentWindow ("NeonSynth speed test", Colour (0xff10131f), closeButton)
    {
        setUsingNativeTitleBar (true);
        setContentNonOwned (&panel, true);
        centreWithSize (getWidth(), getHeight());
        setVisible (true);
    }

    void closeButtonPressed() override { JUCEApplication::getInstance()->systemRequestedQuit(); }
    Panel panel;
};
} // namespace

class SpeedTestApp final : public JUCEApplication
{
public:
    const String getApplicationName() override    { return "NeonSynth speed test"; }
    const String getApplicationVersion() override { return "2"; }

    void initialise (const String&) override
    {
        const auto args = getCommandLineParameterArray();
        Desktop::getInstance().setScreenSaverEnabled (false);

        if (args.contains ("--auto"))
        {
            start (Desktop::getInstance().getDisplays().getPrimaryDisplay()->logicalBounds.getSmallestIntegerContainer(), args.contains ("--short"), [this] (String report)
            {
                save (report);
                std::cout << report << std::endl;
                quit();
            });
            return;
        }

        window = std::make_unique<PanelWindow>();
        window->panel.onShowFile = [this] { file.revealToUser(); };
        window->panel.onMain = [this]
        {
            if (file != File()) { quit(); return; }
            const auto* display = Desktop::getInstance().getDisplays().getDisplayForRect (window->getScreenBounds());
            window->setVisible (false);
            start (display->logicalBounds.getSmallestIntegerContainer(), false, [this] (String report)
            {
                const bool saved = save (report);
                test.reset();
                window->panel.showResult (saved ? "Done, thank you.\n\nThe result is in \"" + file.getFileName() + "\" on your desktop. Send that file back in the chat."
                                                      "\n\nIt holds the times, the screen size, and the names of the processor, graphics card and Windows version. Nothing was sent anywhere."
                                                : "The test ran, but the result file could not be written to\n" + file.getFullPathName());
                window->setVisible (true);
                window->toFront (true);
            });
        };
    }

    void shutdown() override { test.reset(); window.reset(); }
    void systemRequestedQuit() override { quit(); }

private:
    void start (juce::Rectangle<int> area, bool shortRun, std::function<void (String)> whenDone)
    {
        test = std::make_unique<TestScreen> (area, shortRun, std::move (whenDone));
    }

    /** A second run, on another screen say, is added below the first. */
    bool save (const String& report)
    {
        file = File::getSpecialLocation (File::userDesktopDirectory).getChildFile ("NeonSynth speed test 2.txt");
        return file.appendText (report + newLine + "----" + newLine + newLine);
    }

    File file;
    std::unique_ptr<PanelWindow> window;
    std::unique_ptr<TestScreen> test;
};

START_JUCE_APPLICATION (SpeedTestApp)
