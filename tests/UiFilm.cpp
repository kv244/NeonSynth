// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    UiFilm: plays a timeline through the synth and films its window (v1.18.3). Not a test.

    The site's teaser (docs/demo/teaser.py) is made with it: every sound is the processor's own
    output and every picture its own editor, in step, because each video frame is taken after
    exactly that frame's samples have been rendered. No sound card is needed; Linux needs an X display.

        UiFilm TIMELINE OUT.wav [--frames]

    TIMELINE is text, one event a line, sorted by time, in seconds:

        length S                  how much to render (first line)
        T preset N                loads program N (0-based)
        T set ID VALUE            a parameter, in its own units (12 = 12 dB, on = 1, a choice's index)
        T turn ID VALUE           the same as a turn of the knob: the code panel follows it
        T on NOTE VELOCITY        MIDI, velocity 1 to 127
        T off NOTE
        T click ID                a button of the window, by component ID
        T key C                   Ctrl + C: 1 to 4 are the pages
        T closepanel              hides the code panel, as Esc does
        T cam X Y W H SCALE       what the next frames show, in the window's 1280 x 860 units

    With --frames the frames go to standard output, 30 a second: a line "X Y W H PXW PXH", then
    PXW x PXH x 3 bytes of RGB. Messages go to standard error.
*/
#include "EditorTestSupport.h"
#include "plugin/NeonSynthProcessor.h"
#include "gui/CodePanel.h"
#include "gui/NeonSynthEditor.h"

namespace
{
    constexpr double sampleRate = 48000.0;
    constexpr int maxBlock = 256;
    constexpr int framesPerSecond = 30;
    constexpr int samplesPerFrame = static_cast<int> (sampleRate) / framesPerSecond;

    struct Event
    {
        juce::int64 at = 0;
        juce::StringArray words;   // the event's name, then its values
    };

    struct Camera
    {
        juce::Rectangle<int> area { 0, 0, 1280, 860 };
        float scale = 1.0f;
    };

    int fail (const juce::String& why)
    {
        std::fprintf (stderr, "UiFilm: %s\n", why.toRawUTF8());
        return 1;
    }

    class Film
    {
    public:
        Film()
        {
            processor.setRateAndBufferSizeDetails (sampleRate, maxBlock);
            processor.prepareToPlay (sampleRate, maxBlock);
        }

        bool openWindow()
        {
            editor.reset (processor.createEditorAndMakeActive());
            window = dynamic_cast<NeonSynthEditor*> (editor.get());
            editortest::pump (200);
            return window != nullptr;
        }

        /** False (with a message) if the event names something that is not there. */
        bool apply (const Event& e, juce::MidiBuffer& midi)
        {
            const auto& name = e.words[0];
            const auto number = [&] (int i) { return e.words[i].getFloatValue(); };
            const auto whole  = [&] (int i) { return e.words[i].getIntValue(); };
            if (name == "on" || name == "off")
            {
                midi.addEvent (name == "on" ? juce::MidiMessage::noteOn (1, whole (1), static_cast<juce::uint8> (whole (2)))
                                            : juce::MidiMessage::noteOff (1, whole (1)), 0);
                return true;
            }
            if (name == "preset")
            {
                processor.setCurrentProgram (whole (1));
                return true;
            }
            if (name == "set" || name == "turn")
                return setParameter (e.words[1], number (2), name == "turn");
            if (name == "cam")
            {
                camera = { { whole (1), whole (2), whole (3), whole (4) }, number (5) };
                return true;
            }
            if (window == nullptr)
                return true;   // sound only: the window's events do nothing
            if (name == "closepanel")
            {
                window->getCodePanel().hideNow();
                return true;
            }
            if (name == "key")
                return window->keyPressed (juce::KeyPress (e.words[1][0], juce::ModifierKeys::commandModifier, 0));
            if (name == "click")
                if (auto* button = dynamic_cast<juce::Button*> (editortest::find (*window, e.words[1])))
                {
                    button->setToggleState (true, juce::sendNotificationSync);
                    if (button->onClick != nullptr)
                        button->onClick();
                    return true;
                }
            return false;
        }

        void render (juce::AudioBuffer<float>& out, int start, int count, juce::MidiBuffer& midi)
        {
            juce::AudioBuffer<float> block (out.getArrayOfWritePointers(), 2, start, count);
            block.clear();
            processor.processBlock (block, midi);
            midi.clear();
        }

        /** The window as it is now, to standard output. The wait lets its 30 Hz timers tick once a frame. */
        bool writeFrame()
        {
            const auto due = lastFrame + 1000.0 / framesPerSecond;
            editortest::pump (juce::jmax (2, static_cast<int> (std::ceil (due - juce::Time::getMillisecondCounterHiRes()))));
            lastFrame = juce::Time::getMillisecondCounterHiRes();
            const auto image = window->createComponentSnapshot (camera.area, true, camera.scale).convertedToFormat (juce::Image::RGB);
            const juce::Image::BitmapData pixels (image, juce::Image::BitmapData::readOnly);
            const auto area = camera.area;
            std::printf ("%d %d %d %d %d %d\n", area.getX(), area.getY(), area.getWidth(), area.getHeight(), pixels.width, pixels.height);
            std::vector<juce::uint8> row (static_cast<size_t> (pixels.width) * 3);
            for (int y = 0; y < pixels.height; ++y)
            {
                for (int x = 0; x < pixels.width; ++x)
                {
                    const auto colour = pixels.getPixelColour (x, y);
                    auto* p = row.data() + static_cast<size_t> (x) * 3;
                    p[0] = colour.getRed();
                    p[1] = colour.getGreen();
                    p[2] = colour.getBlue();
                }
                if (std::fwrite (row.data(), 1, row.size(), stdout) != row.size())
                    return false;
            }
            return true;
        }

    private:
        bool setParameter (const juce::String& id, float value, bool asGesture)
        {
            auto* p = processor.getAPVTS().getParameter (id);
            if (p == nullptr)
                return false;
            if (asGesture)
                p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (value));
            if (asGesture)
                p->endChangeGesture();
            return true;
        }

        NeonSynthProcessor processor;
        std::unique_ptr<juce::AudioProcessorEditor> editor;
        NeonSynthEditor* window = nullptr;
        Camera camera;
        double lastFrame = 0.0;
    };
}

int main (int argc, char** argv)
{
    if (argc < 3)
        return fail ("usage: UiFilm TIMELINE OUT.wav [--frames]");
    const juce::ScopedJuceInitialiser_GUI juceInit;
    const auto file = [] (const char* path) { return juce::File::getCurrentWorkingDirectory().getChildFile (juce::String::fromUTF8 (path)); };
    const bool frames = argc > 3 && juce::String (argv[3]) == "--frames";

    juce::StringArray lines;
    file (argv[1]).readLines (lines);
    int total = 0;
    std::vector<Event> events;
    for (const auto& line : lines)
    {
        auto words = juce::StringArray::fromTokens (line, " ", {});
        words.removeEmptyStrings();
        if (words.isEmpty())
            continue;
        if (words[0] == "length")
        {
            total = juce::roundToInt (words[1].getDoubleValue() * sampleRate);
            continue;
        }
        Event e;
        e.at = juce::roundToInt (words[0].getDoubleValue() * sampleRate);
        words.remove (0);
        if (words.isEmpty() || (! events.empty() && e.at < events.back().at))
            return fail ("empty or out of order: " + line);
        e.words = words;
        events.push_back (std::move (e));
    }
    if (total <= 0)
        return fail ("no length in " + juce::String (argv[1]));

    const auto film = std::make_unique<Film>();   // on the heap: the processor is about 400 KB
    if (frames && ! film->openWindow())
        return fail ("the window did not open");

    juce::AudioBuffer<float> out (2, total);
    juce::MidiBuffer midi;
    size_t next = 0;
    for (int at = 0; at < total;)
    {
        for (; next < events.size() && events[next].at <= at; ++next)
            if (! film->apply (events[next], midi))
                return fail ("cannot do: " + events[next].words.joinIntoString (" "));
        const int frameEnd = (at / samplesPerFrame + 1) * samplesPerFrame;
        int end = juce::jmin (at + maxBlock, frameEnd, total);
        if (next < events.size())
            end = static_cast<int> (juce::jmin (static_cast<juce::int64> (end), events[next].at));
        film->render (out, at, end - at, midi);
        at = end;
        if (frames && at == frameEnd && ! film->writeFrame())
            return fail ("standard output closed");
    }

    const auto wavFile = file (argv[2]);
    wavFile.deleteFile();
    std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (wavFile);
    juce::WavAudioFormat wav;
    const auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions{}.withSampleRate (sampleRate).withNumChannels (2).withBitsPerSample (24));
    if (writer == nullptr || ! writer->writeFromAudioSampleBuffer (out, 0, total))
        return fail ("cannot write " + wavFile.getFullPathName());
    return 0;
}
