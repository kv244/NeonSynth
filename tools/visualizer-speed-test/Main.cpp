// Speed test for the visualizer planned for v1.18.4: how fast does the approved 3D scene draw on
// this PC, in a real window, full screen? About a minute, no sound; the result is a text file on
// the desktop. Not part of NeonSynth and never installed with it.
//
//   NeonSynth-SpeedTest            a small window to drag to the screen to test, then Start
//   NeonSynth-SpeedTest --auto     no questions: test the main screen, print the result, quit
//   ... --auto --short             the same in a few seconds (for the build machine)

#include "Scene.h"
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

        report << "NeonSynth visualizer speed test 1, " << Time::getCurrentTime().toString (true, true) << newLine
               << "Screen: " << width << " x " << height << " pixels, scaling " << roundToInt (scale * 100) << "%";
        if (display != nullptr && display->verticalFrequencyHz.has_value())
            report << ", " << String (*display->verticalFrequencyHz, 1) << " Hz";
        report << newLine
               << "PC: " << SystemStats::getCpuModel().trim() << ", " << SystemStats::getNumPhysicalCpus() << " cores ("
               << SystemStats::getNumCpus() << " threads), " << SystemStats::getOperatingSystemName() << newLine
               << "Graphics: " << graphicsCards() << newLine
               << "Goal: a new picture every 33.3 ms. All times are in ms." << newLine;

        const auto engines = getPeer()->getAvailableRenderingEngines();
        const int direct2D = engines.indexOf ("Direct2D"), software = jmax (0, engines.indexOf ("Software Renderer"));
        const int original = getPeer()->getCurrentRenderingEngine();
        report << "Drawing engines: " << engines.joinIntoString (", ") << "; JUCE starts with " << engines[original] << newLine;

        if (direct2D >= 0)
            ways.push_back ({ "Direct2D, drawn in the window", direct2D, false });
        ways.push_back ({ "Software, drawn in the window", software, false });
        ways.push_back ({ "Software, drawn on a background thread, shown with " + engines[original], original, true });

        MessageManager::callAsync ([safe = SafePointer<TestScreen> (this)] { if (safe != nullptr) safe->startWay (0); });
    }

    ~TestScreen() override { vblank = {}; painter.reset(); }

    void paint (Graphics& g) override
    {
        const double t0 = nowMs();
        {
            const Graphics::ScopedSaveState state (g);
            g.addTransform (AffineTransform::scale ((float) (1.0 / scale)));   // real pixels, whatever the scaling

            if (painter != nullptr)
            {
                g.fillAll (Colours::black);
                if (const auto picture = painter->latest(); picture.isValid())
                    g.drawImageAt (picture, 0, 0);
            }
            else
                scene.draw (g, width, height);
        }

        if (! running)
            return;

        const double t1 = nowMs();
        const bool isPaced = ! freeRunning;

        if (t1 - wayStart > warmUpMs)
        {
            if (isPaced)
            {
                drawing.ms.push_back (t1 - t0);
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
            if (safe->freeRunning && safe->painter == nullptr) safe->next();
        });
    }

    bool keyPressed (const KeyPress& key) override
    {
        if (key != KeyPress::escapeKey) return false;
        finish ("Stopped with Esc before the end.");
        return true;
    }

private:
    struct Way { String name; int engine; bool background; };

    void startWay (size_t index)
    {
        way = index;
        painter.reset();
        scene.reset();
        ticksDone = 0;
        drawing = whole = gaps = {};
        freeFrames = lastFinished = 0;
        lastPaint = 0;
        freeRunning = false;

        if (auto* peer = getPeer(); peer->getCurrentRenderingEngine() != ways[way].engine)
            peer->setCurrentRenderingEngine (ways[way].engine);

        if (ways[way].background)
        {
            painter = std::make_unique<Painter> (scene, width, height);
            painter->prepare = [this] { catchUp(); };
        }

        wayStart = nextDue = nowMs();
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
        if (painter != nullptr) { painter->request(); return; }
        catchUp();
        repaint();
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

        const double freeSeconds = (nowMs() - freeStart) / 1000.0;
        int late = 0;
        for (double gap : gaps.ms) late += gap > 50.0 ? 1 : 0;
        double shown = 0;
        for (double gap : gaps.ms) shown += gap;

        report << newLine << (int) way + 1 << ". " << ways[way].name << newLine;
        if (ways[way].background)
            report << "   Drawing on the thread:  " << paced.summary() << newLine;
        else
            report << "   Drawing:                " << drawing.summary() << newLine;
        report << "   Window thread in all:   " << whole.summary() << newLine
               << "   Between two pictures:   " << gaps.summary() << newLine
               << "   Pictures a second:      " << String (shown > 0 ? 1000.0 * (double) gaps.ms.size() / shown : 0.0, 1) << " (goal 30), late by half a picture or more: "
               << late << " of " << (int) gaps.ms.size() << newLine
               << "   As fast as it can:      " << String (freeFrames / freeSeconds, 1) << " a second" << newLine;

        if (way + 1 < ways.size()) startWay (way + 1);
        else                       finish ("Finished.");
    }

    void finish (const String& last)
    {
        running = false;
        vblank = {};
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
    VBlankAttachment vblank;
    Times drawing, whole, gaps, paced;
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
    const String getApplicationVersion() override { return "1"; }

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
        file = File::getSpecialLocation (File::userDesktopDirectory).getChildFile ("NeonSynth speed test.txt");
        return file.appendText (report + newLine + "----" + newLine + newLine);
    }

    File file;
    std::unique_ptr<PanelWindow> window;
    std::unique_ptr<TestScreen> test;
};

START_JUCE_APPLICATION (SpeedTestApp)
