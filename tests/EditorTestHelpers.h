// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
// The offscreen editor tests' helpers and fixture (v1.14.0: EditorTests.cpp, which had grown to
// 100 KB, was split into EditorTests, EditorViewTests, EditorLookTests and HarmonicsViewTests;
// what they share is here, on top of EditorTestSupport.h).
#include "plugin/NeonSynthProcessor.h"
#include "gui/ScopeView.h"
#include "gui/LevelMeter.h"
#include "gui/AdsrView.h"
#include "gui/VoiceLights.h"
#include "gui/NeonSynthEditor.h"
#include "gui/HarmonicsView.h"
#include "gui/SpectrumView.h"
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include "EditorTestSupport.h"

namespace editortest
{





    /** Counts begin/end change gestures per parameter index. */
    struct GestureLog : juce::AudioProcessorListener
    {
        std::map<int, int> begins, ends;
        void audioProcessorParameterChanged (juce::AudioProcessor*, int, float) override {}
        int changesOnMessageThread = 0, changesElsewhere = 0;
        void audioProcessorChanged (juce::AudioProcessor*, const ChangeDetails&) override
        {
            ++(juce::MessageManager::getInstance()->isThisTheMessageThread() ? changesOnMessageThread : changesElsewhere);
        }
        void audioProcessorParameterChangeGestureBegin (juce::AudioProcessor*, int index) override { ++begins[index]; }
        void audioProcessorParameterChangeGestureEnd   (juce::AudioProcessor*, int index) override { ++ends[index]; }
        void clear() { begins.clear(); ends.clear(); }
        bool oneGesture (int index) const
        {
            const auto b = begins.find (index), e = ends.find (index);
            return b != begins.end() && e != ends.end() && b->second == e->second && b->second >= 1;
        }
    };

    //==========================================================================
    // Synthetic mouse events, delivered straight to the component (no hit-testing).
    struct Mouse
    {
        juce::int64 time = 1000;   // every event a new time: Slider ignores a wheel event with a repeated time
        juce::Point<float> downAt;

        juce::MouseEvent event (juce::Component& c, juce::Point<float> at, juce::ModifierKeys mods, bool dragged)
        {
            time += 20;
            return { juce::Desktop::getInstance().getMainMouseSource(), at, mods,
                     juce::MouseInputSource::defaultPressure, 0.0f, 0.0f, 0.0f, 0.0f,
                     &c, &c, juce::Time (time), downAt, juce::Time (time), 1, dragged };
        }

        void down (juce::Component& c, juce::Point<float> at, juce::ModifierKeys mods = juce::ModifierKeys::leftButtonModifier)
        {
            downAt = at;
            c.mouseDown (event (c, at, mods, false));
        }
        void drag (juce::Component& c, juce::Point<float> at, juce::ModifierKeys mods = juce::ModifierKeys::leftButtonModifier)
        {
            c.mouseDrag (event (c, at, mods, true));
        }
        void up (juce::Component& c, juce::Point<float> at, bool dragged)
        {
            c.mouseUp (event (c, at, {}, dragged));
        }
        void click (juce::Component& c, juce::Point<float> at)
        {
            down (c, at);
            up (c, at, false);
        }
        void wheel (juce::Component& c, juce::Point<float> at, float deltaY)
        {
            juce::MouseWheelDetails w {};
            w.deltaY = deltaY;
            c.mouseWheelMove (event (c, at, {}, false), w);
        }
    };

    //==========================================================================
    inline juce::RangedAudioParameter* parameter (NeonSynthProcessor& p, const juce::String& id)
    {
        return p.getAPVTS().getParameter (id);
    }

    inline float valueOf (NeonSynthProcessor& p, const juce::String& id)
    {
        return p.getAPVTS().getRawParameterValue (id)->load();
    }

    inline void set (NeonSynthProcessor& p, const juce::String& id, float value)
    {
        auto* param = parameter (p, id);
        param->setValueNotifyingHost (param->convertTo0to1 (value));
        pump();
    }

    inline int indexOf (NeonSynthProcessor& p, const juce::String& id)
    {
        return parameter (p, id)->getParameterIndex();
    }

    /** Renders a few blocks with a chord, so voices, meters and views have something to show. */
    inline void play (NeonSynthProcessor& p, bool notesOn)
    {
        juce::AudioBuffer<float> buffer (2, 512);
        for (int block = 0; block < 8; ++block)
        {
            juce::MidiBuffer midi;
            if (block == 0)
                for (int note : { 48, 60, 64, 67 })
                    midi.addEvent (notesOn ? juce::MidiMessage::noteOn (1, note, (juce::uint8) 100)
                                           : juce::MidiMessage::noteOff (1, note), 0);
            buffer.clear();
            p.processBlock (buffer, midi);
        }
    }

    /** A mono sine in a temporary WAV file; long enough that loading it takes a moment. */
    inline juce::File writeTestWav (double seconds)
    {
        const auto file = juce::File::createTempFile (".wav");
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::FileOutputStream> (file);
        auto writer = wav.createWriterFor (out, juce::AudioFormatWriterOptions{}.withSampleRate (44100.0).withNumChannels (1).withBitsPerSample (24));

        juce::AudioBuffer<float> b (1, (int) (seconds * 44100.0));
        for (int i = 0; i < b.getNumSamples(); ++i)
            b.setSample (0, i, 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * 330.0 * i / 44100.0));
        writer->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
        return file;
    }

    constexpr int baseWidth = 1280, baseHeight = 860;   // the editor's design size

    constexpr const char* sourceNames[] = { "Oscillator", "Sample", "Granular", "Random" };

    // What the strip under SOURCE shows for each source (1 = shown).
    struct SourceControls { const char* id; bool shown[4]; };
    constexpr SourceControls perSource[] = {
        { "sampleView",   { false, true,  true,  false } },
        { "shapeView",    { true,  false, false, true  } },
        { "smpRoot",      { false, true,  true,  false } },
        { "smpStart",     { false, true,  false, false } },
        { "smpLoopStart", { false, true,  false, false } },
        { "smpLoopEnd",   { false, true,  false, false } },
        { "smpXfade",     { false, true,  false, false } },
        { "grPos",        { false, false, true,  false } },
        { "grScan",       { false, false, true,  false } },
        { "grSize",       { false, false, true,  false } },
        { "grDensity",    { false, false, true,  false } },
        { "grSpray",      { false, false, true,  false } },
        { "grJitter",     { false, false, true,  false } },
        { "chopOvertone", { true,  false, false, true  } },
        { "chopComb",     { true,  false, false, true  } },
        { "noiseLevel",   { true,  false, false, true  } },
        { "foldDrive",    { true,  false, false, true  } },
        { "foldMix",      { true,  false, false, true  } },
        { "foldVel",      { true,  false, false, true  } },   // v1.16.1: VEL -> FOLD DRIVE, beside DRIVE on the strip
        { "ringRatio",    { false, false, false, false } },   // v1.13.0: on the RING tab (see ringControls)
        { "ringHz",       { false, false, false, false } },
        { "ringTrack",    { false, false, false, false } },
        { "ringMix",      { false, false, false, false } },
        { "fmIndex",      { false, false, false, false } },
        { "fmVel",        { false, false, false, false } },   // v1.16.1: on the RING tab, beside INDEX
    };

    // v1.13.0: what the SOURCE panel's RING tab shows, whatever the source.
    constexpr const char* ringControls[] = { "ringRatio", "ringHz", "ringTrack", "ringMix", "fmIndex", "fmVel" };

    inline bool isRingControl (const juce::String& id)
    {
        for (const auto* c : ringControls)
            if (id == c)
                return true;
        return false;
    }

    /** Clicks the SOURCE panel's first tab (0) or RING (1). */
    inline void showSourceTab (juce::Component& ed, int tab)
    {
        if (auto* button = dynamic_cast<juce::Button*> (find (ed, tab == 0 ? "sourceTabButton" : "ringTabButton")))
            if (! button->getToggleState())
                button->triggerClick();
        pump();
    }

    // The ENVELOPE panel's tabs: what each shows (tab 0 = AMP, 1 = FILTER).
    constexpr const char* ampEnvControls[]    = { "adsrView", "attack", "decay", "sustain", "release" };
    constexpr const char* filterEnvControls[] = { "filterAdsrView", "filterAttack", "filterDecay", "filterSustain", "filterRelease" };

    inline bool isFilterEnvControl (const juce::String& id)
    {
        for (const auto* c : filterEnvControls)
            if (id == c)
                return true;
        return false;
    }

    /** Clicks AMP (0) or FILTER (1) in the ENVELOPE panel. */
    inline void showEnvTab (juce::Component& ed, int tab)
    {
        if (auto* button = dynamic_cast<juce::Button*> (find (ed, tab == 0 ? "ampEnvButton" : tab == 1 ? "filterEnvButton" : "pitchEnvButton")))
            if (! button->getToggleState())
                button->triggerClick();
        pump();
    }

    /** True if every listed control is showing (shown) or none is (! shown). */
    inline bool allShowing (juce::Component& ed, const char* const* ids, size_t count, bool shown)
    {
        for (size_t i = 0; i < count; ++i)
            if (auto* c = find (ed, ids[i]); c == nullptr || showing (*c, ed) != shown)
                return false;
        return true;
    }

    // The right-hand column (964, 82, 300 x 548) on the design grid, split into OUTPUT and MODULATION (v1.9.0).
    const juce::Rectangle<int> rightColumn (964, 82, 300, 548);
    const juce::Rectangle<int> outputPanel (964, 82, 300, 266);
    const juce::Rectangle<int> modPanel    (964, 360, 300, 270);
    constexpr const char* outputControls[] = { "gain", "width", "meter", "characterType", "characterMix" };   // CHARACTER, v1.13.0
    constexpr const char* modControls[] = { "lfoShape", "lfoSync", "lfoRate", "lfoDivision", "lfoPitch", "lfoCutoff", "lfoAmp",
                                            "bendRange", "vibrato", "lfoView", "bendBar", "wheelBar",
                                            // v1.16.2: the LFO / TOUCH tabs and the TOUCH tab's aftertouch controls
                                            "lfoTabButton", "touchTabButton", "pressureBar", "atView", "atCutoff", "atAmp", "atVibrato" };

    /** Clicks LFO (0) or TOUCH (1) in the MODULATION panel (v1.16.2). */
    inline void showModTab (juce::Component& ed, int tab)
    {
        if (auto* button = dynamic_cast<juce::Button*> (find (ed, tab == 0 ? "lfoTabButton" : "touchTabButton")))
            if (! button->getToggleState())
                button->triggerClick();
        pump();
    }

    /** The MODULATION tab a parameter's control is on: 1 TOUCH for the aftertouch routes, else 0 LFO. */
    inline int modTabOf (const juce::String& id)
    {
        return id.startsWith ("at") && id != "attack" ? 1 : 0;
    }


    /** True if some label in the editor shows exactly this text. */
    inline bool labelShows (juce::Component& root, const juce::String& text)
    {
        if (auto* label = dynamic_cast<juce::Label*> (&root); label != nullptr && label->isVisible() && label->getText() == text)
            return true;
        for (auto* child : root.getChildren())
            if (labelShows (*child, text))
                return true;
        return false;
    }

    /** Saves an image into NEONSYNTH_SNAPSHOT_DIR, if that is set. */
    inline void saveSnapshot (const juce::Image& image, const juce::String& name)
    {
        // JUCE's call instead of std::getenv, which MSVC deprecates.
        if (const auto dir = juce::SystemStats::getEnvironmentVariable ("NEONSYNTH_SNAPSHOT_DIR", {}); dir.isNotEmpty() && image.isValid())
            if (juce::File (dir).createDirectory().wasOk())
            {
                // FileOutputStream appends to an existing file: start each image afresh.
                const auto file = juce::File (dir).getChildFile (name + ".png");
                file.deleteFile();
                if (juce::FileOutputStream out (file); out.openedOk())
                    juce::PNGImageFormat().writeImageToStream (image, out);
            }
    }

    /** WCAG 2 contrast ratio between two opaque colours (1 to 21). */
    inline double contrast (juce::Colour a, juce::Colour b)
    {
        auto luminance = [] (juce::Colour c)
        {
            auto channel = [] (juce::uint8 v)
            {
                const double x = v / 255.0;
                return x <= 0.04045 ? x / 12.92 : std::pow ((x + 0.055) / 1.055, 2.4);
            };
            return 0.2126 * channel (c.getRed()) + 0.7152 * channel (c.getGreen()) + 0.0722 * channel (c.getBlue());
        };
        const double la = luminance (a), lb = luminance (b);
        return (juce::jmax (la, lb) + 0.05) / (juce::jmin (la, lb) + 0.05);
    }

    /** Pixels in an area that are clearly the modulation green (and not cyan, magenta or grey). */
    inline int greenPixels (const juce::Image& image)
    {
        int count = 0;
        for (int y = 0; y < image.getHeight(); ++y)
            for (int x = 0; x < image.getWidth(); ++x)
            {
                const auto c = image.getPixelAt (x, y);
                count += c.getGreen() > 90 && c.getGreen() > c.getRed() + 30 && c.getGreen() > c.getBlue() + 30 ? 1 : 0;
            }
        return count;
    }

    /** Shows a page (v1.14.0): 0 = PLAY, 1 = FEEDBACK, 2 = FX (v1.15.0), by clicking its tab. */
    inline void showPage (juce::Component& ed, int page)
    {
        static constexpr const char* tabs[] = { "playPageTab", "feedbackPageTab", "fxPageTab", "grainPageTab" };   // v1.16.5: GRAIN
        if (auto* tab = dynamic_cast<juce::Button*> (find (ed, tabs[juce::jlimit (0, 3, page)])))
            tab->triggerClick();
        pump();
    }

    /** The page a parameter's control is on (v1.14.0): the feedback routes are on FEEDBACK, the
        chorus, the echo and the reverb (v1.15.1) on FX (v1.15.0); the pitch envelope is on PLAY, on its PITCH tab;
        the grain cloud's spreads and switches on GRAIN (v1.16.5). */
    inline int pageOf (const juce::String& id)
    {
        if (id == "grSizeSpread" || id == "grPanSpread" || id == "grFreeze" || id == "grScanSync")
            return 3;
        return id.startsWith ("fb") || id == "feedbackVel" || id == "lfoFeedback" ? 1 : id.startsWith ("chorus") || id.startsWith ("echo") || id.startsWith ("reverb") ? 2 : 0;
    }

    /** The envelope tab a parameter's control is on: 1 FILTER, 2 PITCH (v1.15.0), else 0 AMP. */
    inline int envTabOf (const juce::String& id)
    {
        return id.startsWith ("pitchEnv") || id == "pitchVel" ? 2 : isFilterEnvControl (id) ? 1 : 0;
    }

    /** Holds one note (or lets it go), rendering a few blocks so the voices report it. */
    inline void playNote (NeonSynthProcessor& p, int note, bool on)
    {
        juce::AudioBuffer<float> buffer (2, 512);
        for (int block = 0; block < 8; ++block)
        {
            juce::MidiBuffer midi;
            if (block == 0)
                midi.addEvent (on ? juce::MidiMessage::noteOn (1, note, (juce::uint8) 100) : juce::MidiMessage::noteOff (1, note), 0);
            buffer.clear();
            p.processBlock (buffer, midi);
        }
    }

    /** The processor and its editor, opened offscreen at 100% (as each program's main() did). */
    struct EditorFixture
    {
        juce::ScopedJuceInitialiser_GUI juceInit;
        NeonSynthProcessor processor;
        GestureLog gestures;
        std::unique_ptr<juce::AudioProcessorEditor> editor;
        int openedWidth = 0, openedHeight = 0;
        Mouse mouse;

        /** Opens the editor; false (and a FAIL line) if the processor made none. */
        bool open()
        {
            processor.setRateAndBufferSizeDetails (48000.0, 512);
            processor.prepareToPlay (48000.0, 512);
            processor.addListener (&gestures);
            // v1.16.2: no MIDI learn mapping from (or written to) the user's Documents folder.
            processor.getMidiLearn().setDefaultFile ({});
            processor.getMidiLearn().forgetAll();
            editor.reset (processor.createEditorAndMakeActive());
            if (editor == nullptr)
            {
                std::printf ("FAIL  the processor made no editor\n");
                return false;
            }
            openedWidth = editor->getWidth();
            openedHeight = editor->getHeight();
            editor->setSize (baseWidth, baseHeight);   // the checks run at 100%, whatever size the editor opened at
            pump (200);   // the built-in pad loads on a background thread
            return true;
        }

        ~EditorFixture()
        {
            processor.removeListener (&gestures);
            editor.reset();
            processor.releaseResources();
        }
    };
}
