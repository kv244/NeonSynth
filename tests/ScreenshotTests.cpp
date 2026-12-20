// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    Screenshot comparison (v1.14.0): the editor rendered to an image and compared with the
    reference PNGs in tests/screenshots, one per page (play.png, feedback.png, and fx.png since v1.15.0;
    touch.png, MODULATION's TOUCH tab, since v1.16.2; grain.png, the GRAIN page with Source Granular, since v1.16.5).

    The editor is never put on the desktop: it is rendered with createComponentSnapshot at
    100% (1280 x 860), in a fixed state: a new processor's defaults, the chosen page, the
    scope fed nothing (no audio is ever rendered), so the voice lights are idle and nothing
    moves. JUCE renders the text in software from the fonts NeonSynth embeds, so the image
    should not depend on the machine; to allow for small differences between machines
    (antialiasing, a library's rounding) a pixel only counts as different when one of its
    channels differs by more than `channelTolerance`, and a page fails only when more than
    `maxDifferingShare` of its pixels differ.

    On a failure it prints which page differs, how many pixels, the largest channel
    difference and the box the differences lie in, and writes <page>-actual.png and
    <page>-diff.png (the differing pixels in red over the dimmed reference) into the output
    folder: ./screenshot-diffs, or the folder given with --out (CI keeps it as an artifact).

    A layout change updates the references in the same commit:
        ScreenshotTests --write          (writes every page's reference into tests/screenshots)
    v1.16.2: ScreenshotTests --figures DIR renders the v1.16.2 features at 200% into DIR (the
    LFO and TOUCH tabs with some pressure, a chord under the lights, MIDI learn's tags, an armed
    control and its menu), for review; it compares nothing.
    v1.17.3: ScreenshotTests --heard DIR renders the SHAPE strip and the scope at 200% with a note
    sounding (a resonant low-pass saw, a soft saw, a ring at RATIO 1.5, a high-passed square), for review.
    v1.18.2: slow.png, PLAY with the scope's SLOW on (no note), is compared like the pages; ScreenshotTests
    --slow DIR renders SLOW at 200% with a note sounding (running, paused + pinned + STEP, [CODE], Sample), for review.
    On Linux it needs an X display, as EditorTests does (in CI: xvfb-run).
*/
#include "plugin/NeonSynthProcessor.h"
#include "gui/NeonSynthEditor.h"
#include "DesktopWindowSupport.h"   // --figures opens the MIDI learn menu, a real window
#include <cstdio>

namespace
{
    constexpr int baseWidth = 1280, baseHeight = 860;   // the editor's design size, rendered at 100%

    // A pixel differs when a channel differs by more than this (0 to 255) ...
    constexpr int channelTolerance = 24;
    // ... and a page fails when more than this share of its pixels differ (0.05%: about 550 pixels).
    constexpr double maxDifferingShare = 0.0005;

    struct Page { const char* name; int index; int envelopeTab = 0; int modTab = 0; bool granular = false; bool slow = false; };
    // The page shown, as kept in the session ("page", see NeonSynthEditor). v1.15.0: FX, and PLAY
    // with the ENVELOPE panel's PITCH tab (at AMOUNT +24, DECAY 80 ms, so the curve shows).
    // v1.16.2: PLAY with MODULATION's TOUCH tab. v1.16.5: GRAIN, with Source Granular (else the
    // page is dimmed), the default pad, POS 50%, FREEZE and SCAN SYNC on, spreads 40% / 60%; no note
    // plays, so the cloud is empty (live grains would make the picture unrepeatable).
    constexpr Page pages[] = { { "play", 0 }, { "feedback", 1 }, { "fx", 2 }, { "pitch", 0, 2 }, { "touch", 0, 0, 1 },
                               { "grain", 3, 0, 0, true }, { "slow", 0, 0, 0, false, true } };
    // v1.18.2: slow.png, PLAY with the scope's SLOW on (no note: its faint "play a note" state, the bar dimmed).

    juce::File referenceDir() { return juce::File (NEONSYNTH_TESTS_DIR).getChildFile ("screenshots"); }

    void pump (int milliseconds)
    {
        juce::MessageManager::getInstance()->runDispatchLoopUntil (milliseconds);
    }

    bool writePng (const juce::Image& image, const juce::File& file)
    {
        if (! file.getParentDirectory().createDirectory().wasOk())
            return false;
        file.deleteFile();   // FileOutputStream appends to an existing file
        juce::FileOutputStream out (file);
        return out.openedOk() && juce::PNGImageFormat().writeImageToStream (image, out);
    }

    /** The editor for a new processor, in the fixed state, on the given page, rendered at 100%. */
    juce::Image render (const Page& page)
    {
        NeonSynthProcessor processor;
        processor.setRateAndBufferSizeDetails (48000.0, 512);
        processor.prepareToPlay (48000.0, 512);
        processor.getAPVTS().state.setProperty ("page", page.index, nullptr);
        processor.getAPVTS().state.setProperty ("envelopeTab", page.envelopeTab, nullptr);
        processor.getAPVTS().state.setProperty ("modTab", page.modTab, nullptr);
        if (page.slow)
            processor.getAPVTS().state.setProperty ("slowView", true, nullptr);
        processor.getMidiLearn().setDefaultFile ({});   // v1.16.2: no MIDI learn tags from the user's last mapping
        processor.getMidiLearn().forgetAll();
        if (page.envelopeTab == 2)
            for (auto [id, value] : { std::pair { "pitchEnvAmount", 24.0f }, std::pair { "pitchEnvDecay", 80.0f } })
                if (auto* p = processor.getAPVTS().getParameter (id))
                    p->setValueNotifyingHost (p->convertTo0to1 (value));

        if (page.granular)
            for (auto [id, value] : { std::pair { "source", 2.0f }, std::pair { "grPos", 0.5f }, std::pair { "grFreeze", 1.0f },
                                      std::pair { "grScanSync", 1.0f }, std::pair { "grSizeSpread", 40.0f }, std::pair { "grPanSpread", 60.0f } })
                if (auto* p = processor.getAPVTS().getParameter (id))
                    p->setValueNotifyingHost (p->convertTo0to1 (value));

        std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditorAndMakeActive());
        if (editor == nullptr)
            return {};
        editor->setSize (baseWidth, baseHeight);
        pump (200);   // the built-in pad loads on a background thread; the editor's timer settles
        auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f)
                         .convertedToFormat (juce::Image::RGB);
        processor.editorBeingDeleted (editor.get());
        editor.reset();
        processor.releaseResources();
        return image;
    }

    /** --figures: the v1.16.2 GUI in use, at 200%, as PNGs in `dir`. False if one could not be written. */
    bool writeFigures (const juce::File& dir)
    {
        desktoptest::ignoreXErrorsLikeAJuceApplication();
        NeonSynthProcessor processor;
        processor.setRateAndBufferSizeDetails (48000.0, 512);
        processor.prepareToPlay (48000.0, 512);
        processor.getMidiLearn().setDefaultFile ({});
        processor.getMidiLearn().forgetAll();
        auto& apvts = processor.getAPVTS();
        const auto set = [&apvts] (const char* id, float value)
        {
            if (auto* p = apvts.getParameter (id))
                p->setValueNotifyingHost (p->convertTo0to1 (value));
        };
        const auto play = [&processor] (const juce::MidiMessage& message)
        {
            juce::AudioBuffer<float> buffer (2, 512);
            juce::MidiBuffer midi;
            midi.addEvent (message, 0);
            processor.processBlock (buffer, midi);
        };

        std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditorAndMakeActive());
        if (editor == nullptr)
            return false;
        editor->setSize (baseWidth, baseHeight);
        pump (300);
        bool ok = true;
        const auto shot = [&] (juce::Rectangle<int> area, const char* name)
        {
            const auto image = editor->createComponentSnapshot (area, true, 2.0f);
            const bool written = writePng (image, dir.getChildFile (juce::String (name) + ".png"));
            std::printf ("  %s  %s.png (%d x %d)\n", written ? "WROTE" : "FAIL ", name, image.getWidth(), image.getHeight());
            ok = ok && written;
        };
        const juce::Rectangle<int> window (0, 0, baseWidth, baseHeight), modPanel (956, 352, 316, 286), header (620, 14, 644, 64);

        // 1. The LFO tab (the default), the whole window.
        shot (window, "01-lfo-tab-window");
        shot (modPanel, "02-lfo-tab-modulation");

        // 2. TOUCH, a key held and pressed harder, then eased off to 62%: two seconds of pressure.
        apvts.state.setProperty ("modTab", 1, nullptr);
        std::function<juce::Component* (juce::Component&, const juce::String&)> find = [&find] (juce::Component& root, const juce::String& id) -> juce::Component*
        {
            for (auto* child : root.getChildren())
            {
                if (child->getComponentID() == id)
                    return child;
                if (auto* found = find (*child, id))
                    return found;
            }
            return nullptr;
        };
        if (auto* touch = dynamic_cast<juce::Button*> (find (*editor, "touchTabButton")))
            touch->triggerClick();
        set ("atCutoff", 1.5f);
        set ("atVibrato", 30.0f);
        play (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100));
        for (int frame = 0; frame < 60; ++frame)
        {
            const float t = (float) frame / 59.0f;
            const float pressure = t < 0.3f ? t / 0.3f : t < 0.55f ? 1.0f - 0.5f * std::sin ((t - 0.3f) * 25.0f) * 0.3f : 0.62f;
            play (juce::MidiMessage::channelPressureChange (1, juce::roundToInt (juce::jlimit (0.0f, 1.0f, pressure) * 127.0f)));
            pump (34);
        }
        shot (modPanel, "03-touch-tab-modulation");
        shot (window, "04-touch-tab-window");
        play (juce::MidiMessage::channelPressureChange (1, 0));
        play (juce::MidiMessage::noteOff (1, 60));
        for (int block = 0; block < 200; ++block)
            play (juce::MidiMessage::channelPressureChange (1, 0));   // the release ends
        if (auto* lfo = dynamic_cast<juce::Button*> (find (*editor, "lfoTabButton")))
            lfo->triggerClick();
        set ("atCutoff", 0.0f);
        set ("atVibrato", 0.0f);
        pump (300);

        // 3. CHORD: Maj7 with VOICES 3 (B3 drops), then Diatonic in C Major.
        set ("chord", 9.0f);
        set ("voiceCount", 3.0f);
        play (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100));
        pump (300);
        shot (header, "05-chord-header-voices3");
        shot (juce::Rectangle<int> (16, 642, 1248, 80), "06-chord-menu-row");
        play (juce::MidiMessage::noteOff (1, 48));
        for (int block = 0; block < 200; ++block)
            play (juce::MidiMessage::channelPressureChange (1, 0));   // the release ends, so only D's chord lights
        pump (600);
        set ("voiceCount", 16.0f);
        set ("chord", 1.0f);
        set ("seqScale", 1.0f);
        play (juce::MidiMessage::noteOn (1, 50, (juce::uint8) 100));
        pump (300);
        shot (header, "07-chord-header-diatonic");
        play (juce::MidiMessage::noteOff (1, 50));
        for (int block = 0; block < 200; ++block)
            play (juce::MidiMessage::channelPressureChange (1, 0));
        set ("chord", 0.0f);
        set ("seqScale", 0.0f);
        pump (600);

        // 4. MIDI learn: the MiniLab 3 map's tags, DRIVE armed (the outline, the "?" and the header line).
        MidiLearnOverlay* overlay = nullptr;
        for (auto* child : editor->getChildComponent (0)->getChildren())   // the overlay is a child of the content
            if (auto* o = dynamic_cast<MidiLearnOverlay*> (child))
                overlay = o;
        auto* drive = find (*editor, "filterDrive");
        if (overlay == nullptr || drive == nullptr)
            return false;
        const int driveIndex = processor.getAPVTS().getParameter ("filterDrive")->getParameterIndex();
        overlay->perform (MidiLearnOverlay::miniLabItem, driveIndex);
        overlay->perform (MidiLearnOverlay::forgetItem, driveIndex);
        pump (200);
        shot (window, "08-learn-minilab-tags-window");
        shot (juce::Rectangle<int> (420, 348, 540, 290), "09-learn-tags-envelope-filter");
        overlay->perform (MidiLearnOverlay::learnItem, driveIndex);
        pump (100);
        shot (juce::Rectangle<int> (770, 356, 182, 274), "10-learn-armed-drive");
        shot (header, "11-learn-armed-header");
        overlay->cancelArm();
        pump (100);

        // 5. The right-click menu on DRIVE, as its own window.
        auto& desktop = juce::Desktop::getInstance();
        const int windowsBefore = desktop.getNumComponents();
        drive->grabKeyboardFocus();
        juce::ModifierKeys::currentModifiers = juce::ModifierKeys (juce::ModifierKeys::rightButtonModifier);
        const auto at = (editor->getLocalArea (drive, drive->getLocalBounds()).getCentre() - overlay->getPosition()).toFloat();
        const juce::MouseEvent down (desktop.getMainMouseSource(), at, juce::ModifierKeys (juce::ModifierKeys::rightButtonModifier),
                                     juce::MouseInputSource::defaultPressure, 0.0f, 0.0f, 0.0f, 0.0f, overlay, overlay,
                                     juce::Time::getCurrentTime(), at, juce::Time::getCurrentTime(), 1, false);
        overlay->mouseDown (down);
        juce::ModifierKeys::currentModifiers = {};
        // At once: with no window manager the menu window never gets the focus, and an open menu
        // closes itself on the next timer tick while no window of the program has it.
        if (desktop.getNumComponents() > windowsBefore)
        {
            auto* menu = juce::Component::getCurrentlyModalComponent();   // the menu, not its shadow window (JUCE 9.0.6+, Windows)
            const auto image = menu->createComponentSnapshot (menu->getLocalBounds(), true, 2.0f);
            ok = writePng (image, dir.getChildFile ("12-learn-menu.png")) && ok;
            std::printf ("  WROTE  12-learn-menu.png (%d x %d)\n", image.getWidth(), image.getHeight());
        }
        else
        {
            std::printf ("  FAIL   the menu did not open\n");
            ok = false;
        }
        juce::PopupMenu::dismissAllActiveMenus();
        pump (100);

        processor.getMidiLearn().forgetAll();
        processor.editorBeingDeleted (editor.get());
        editor.reset();
        processor.releaseResources();
        return ok;
    }

    /** --heard (v1.17.3): the SHAPE strip's two traces with a note sounding, at 200%, as PNGs in `dir`, for review. */
    bool writeHeardFigures (const juce::File& dir)
    {
        struct Case { const char* name; std::vector<std::pair<const char*, float>> values; int note, velocity; };
        const Case cases[] = {
            { "heard-1-no-note", { { "waveform", 3.0f } }, -1, 0 },
            { "heard-2-saw-lowpass-resonant", { { "waveform", 3.0f }, { "cutoff", 500.0f }, { "filterRes", 80.0f } }, 45, 127 },
            { "heard-3-saw-open-soft", { { "waveform", 3.0f }, { "cutoff", 20000.0f }, { "sustain", 0.5f } }, 45, 60 },
            { "heard-4-sine-ring-1.5", { { "waveform", 0.0f }, { "filterEnabled", 0.0f }, { "ringRatio", 1.5f }, { "ringMix", 60.0f } }, 45, 127 },
            { "heard-5-square-highpass", { { "waveform", 1.0f }, { "filterMode", 1.0f }, { "cutoff", 400.0f } }, 45, 127 },
        };
        bool ok = true;
        for (const auto& c : cases)
        {
            NeonSynthProcessor processor;
            processor.setRateAndBufferSizeDetails (48000.0, 512);
            processor.prepareToPlay (48000.0, 512);
            auto& apvts = processor.getAPVTS();
            for (const auto& [id, value] : c.values)
                if (auto* p = apvts.getParameter (id))
                    p->setValueNotifyingHost (p->convertTo0to1 (value));

            std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditorAndMakeActive());
            if (editor == nullptr)
                return false;
            editor->setSize (baseWidth, baseHeight);
            pump (200);
            juce::AudioBuffer<float> buffer (2, 512);
            for (int frame = 0; frame < 40; ++frame)   // about 1.3 s of sound, the editor's timer running between
            {
                for (int b = 0; b < 3; ++b)
                {
                    juce::MidiBuffer midi;
                    if (frame == 0 && b == 0 && c.note >= 0)
                        midi.addEvent (juce::MidiMessage::noteOn (1, c.note, (juce::uint8) c.velocity), 0);
                    processor.processBlock (buffer, midi);
                }
                pump (34);
            }
            for (const auto& [area, suffix] : { std::pair { juce::Rectangle<int> (32, 218, 368, 290), "" },
                                                std::pair { juce::Rectangle<int> (444, 128, 492, 204), "-scope" } })
            {
                const auto image = editor->createComponentSnapshot (area, true, 2.0f);
                const bool written = writePng (image, dir.getChildFile (juce::String (c.name) + suffix + ".png"));
                std::printf ("  %s  %s%s.png\n", written ? "WROTE" : "FAIL ", c.name, suffix);
                ok = ok && written;
            }
            processor.editorBeingDeleted (editor.get());
            editor.reset();
            processor.releaseResources();
        }
        return ok;
    }

    /** --slow (v1.18.2): SLOW on the scope with a resonant saw sounding, at 200%, as PNGs in `dir`, for review:
        running at 4 Hz, paused and pinned after a change and two STEPs, [CODE] over it, and Sample's state. */
    bool writeSlowFigures (const juce::File& dir)
    {
        NeonSynthProcessor processor;
        processor.setRateAndBufferSizeDetails (48000.0, 512);
        processor.prepareToPlay (48000.0, 512);
        auto& apvts = processor.getAPVTS();
        const auto setValue = [&apvts] (const char* id, float value)
        {
            if (auto* p = apvts.getParameter (id))
                p->setValueNotifyingHost (p->convertTo0to1 (value));
        };
        setValue ("waveform", 3.0f);
        setValue ("cutoff", 700.0f);
        setValue ("filterRes", 70.0f);
        apvts.state.setProperty ("slowView", true, nullptr);
        std::unique_ptr<juce::AudioProcessorEditor> editor (processor.createEditorAndMakeActive());
        auto* ed = dynamic_cast<NeonSynthEditor*> (editor.get());
        std::function<juce::Component* (juce::Component&)> findScope = [&findScope] (juce::Component& root) -> juce::Component*
        {
            for (auto* child : root.getChildren())
                if (auto* found = child->getComponentID() == "scopeView" ? child : findScope (*child))
                    return found;
            return nullptr;
        };
        auto* scope = ed != nullptr ? dynamic_cast<OscilloscopeView*> (findScope (*ed)) : nullptr;
        if (scope == nullptr)
            return false;
        editor->setSize (baseWidth, baseHeight);
        pump (200);
        juce::AudioBuffer<float> buffer (2, 512);
        const auto play = [&] (int frames, bool noteOn)
        {
            for (int frame = 0; frame < frames; ++frame)
            {
                for (int b = 0; b < 3; ++b)
                {
                    juce::MidiBuffer midi;
                    if (noteOn && frame == 0 && b == 0)
                        midi.addEvent (juce::MidiMessage::noteOn (1, 45, (juce::uint8) 127), 0);
                    processor.processBlock (buffer, midi);
                }
                pump (34);
            }
        };
        bool ok = true;
        const auto shoot = [&] (const char* name)
        {
            const auto image = editor->createComponentSnapshot ({ 436, 84, 508, 256 }, true, 2.0f);
            const bool written = writePng (image, dir.getChildFile (juce::String (name) + ".png"));
            std::printf ("  %s  %s.png\n", written ? "WROTE" : "FAIL ", name);
            ok = ok && written;
        };
        auto& slow = scope->getSlow();
        shoot ("slow-1-no-note");
        play (30, true);
        setValue ("cutoff", 2500.0f);
        play (8, false);
        play (3, false);
        shoot ("slow-2-running-after-cutoff");
        slow.getPauseButton().triggerClick();
        pump (40);
        slow.getPinButton().triggerClick();
        pump (40);
        setValue ("foldMix", 60.0f);
        setValue ("foldDrive", 6.0f);
        for (int i = 0; i < 2; ++i)
        {
            slow.getStepButton().triggerClick();
            play (3, false);
        }
        shoot ("slow-3-paused-pinned-stepped");
        ed->getCodePanel().showFor (processor.getAPVTS().getParameter ("cutoff")->getParameterIndex());
        play (2, false);
        shoot ("slow-4-code-panel");
        ed->getCodePanel().hideNow();
        setValue ("source", 1.0f);
        play (4, false);
        shoot ("slow-5-sample");
        processor.editorBeingDeleted (editor.get());
        editor.reset();
        processor.releaseResources();
        return ok;
    }

    struct Comparison
    {
        int differing = 0, largest = 0;
        juce::Rectangle<int> box;
        juce::Image diff;
    };

    Comparison compare (const juce::Image& reference, const juce::Image& actual)
    {
        Comparison c;
        c.diff = juce::Image (juce::Image::RGB, reference.getWidth(), reference.getHeight(), true);
        const juce::Image::BitmapData ref (reference, juce::Image::BitmapData::readOnly);
        const juce::Image::BitmapData act (actual, juce::Image::BitmapData::readOnly);
        juce::Image::BitmapData out (c.diff, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < reference.getHeight(); ++y)
            for (int x = 0; x < reference.getWidth(); ++x)
            {
                const auto a = ref.getPixelColour (x, y), b = act.getPixelColour (x, y);
                const int d = juce::jmax (std::abs (a.getRed() - b.getRed()), std::abs (a.getGreen() - b.getGreen()),
                                          std::abs (a.getBlue() - b.getBlue()));
                c.largest = juce::jmax (c.largest, d);
                if (d > channelTolerance)
                {
                    ++c.differing;
                    const juce::Rectangle<int> pixel (x, y, 1, 1);
                    c.box = c.box.isEmpty() ? pixel : c.box.getUnion (pixel);
                    out.setPixelColour (x, y, juce::Colours::red);
                }
                else
                    out.setPixelColour (x, y, a.darker (2.0f));
            }
        return c;
    }
}

int main (int argc, char** argv)
{
    // The references are Linux renders (CI's screenshots job): Windows and macOS draw text with
    // their own rasterisers, about 1% of the pixels differently, so the comparison means nothing
    // there. ctest reports this exit code as skipped (SKIP_RETURN_CODE in CMakeLists.txt).
    if ((juce::SystemStats::getOperatingSystemType() & juce::SystemStats::Linux) == 0)
    {
        std::printf ("SKIPPED: the reference screenshots are Linux renders\n");
        return 77;
    }
    juce::ScopedJuceInitialiser_GUI juceInit;

    bool write = false;
    juce::File outDir = juce::File::getCurrentWorkingDirectory().getChildFile ("screenshot-diffs");
    for (int i = 1; i < argc; ++i)
    {
        const juce::String arg (argv[i]);
        if (arg == "--write")
            write = true;
        else if (arg == "--out" && i + 1 < argc)
            outDir = juce::File::getCurrentWorkingDirectory().getChildFile (argv[++i]);
        else if (arg == "--figures" && i + 1 < argc)
            return writeFigures (juce::File::getCurrentWorkingDirectory().getChildFile (argv[++i])) ? 0 : 1;
        else if (arg == "--heard" && i + 1 < argc)
            return writeHeardFigures (juce::File::getCurrentWorkingDirectory().getChildFile (argv[++i])) ? 0 : 1;
        else if (arg == "--slow" && i + 1 < argc)
            return writeSlowFigures (juce::File::getCurrentWorkingDirectory().getChildFile (argv[++i])) ? 0 : 1;
        else
        {
            std::printf ("usage: ScreenshotTests [--write] [--out DIR] [--figures DIR] [--heard DIR] [--slow DIR]\n");
            return 2;
        }
    }

    int failures = 0;
    std::printf ("Screenshots at 100%% (a pixel differs past %d of 255 in a channel; a page fails past %.2f%% of its pixels)\n",
                 channelTolerance, maxDifferingShare * 100.0);
    for (const auto& page : pages)
    {
        const auto image = render (page);
        const auto refFile = referenceDir().getChildFile (juce::String (page.name) + ".png");
        if (! image.isValid() || image.getWidth() != baseWidth || image.getHeight() != baseHeight)
        {
            std::printf ("  FAIL  %s: the editor did not render at %d x %d\n", page.name, baseWidth, baseHeight);
            ++failures;
            continue;
        }
        if (write)
        {
            const bool ok = writePng (image, refFile);
            std::printf ("  %s  %s: reference written to %s\n", ok ? "WROTE" : "FAIL ", page.name, refFile.getFullPathName().toRawUTF8());
            failures += ok ? 0 : 1;
            continue;
        }

        const auto reference = juce::ImageFileFormat::loadFrom (refFile).convertedToFormat (juce::Image::RGB);
        if (! reference.isValid() || reference.getWidth() != image.getWidth() || reference.getHeight() != image.getHeight())
        {
            std::printf ("  FAIL  %s: no %d x %d reference at %s (write one with --write)\n", page.name, baseWidth, baseHeight,
                         refFile.getFullPathName().toRawUTF8());
            writePng (image, outDir.getChildFile (juce::String (page.name) + "-actual.png"));
            ++failures;
            continue;
        }

        const auto c = compare (reference, image);
        const double share = (double) c.differing / (double) (image.getWidth() * image.getHeight());
        const bool pass = share <= maxDifferingShare;
        std::printf ("  %s  %s: %d pixels differ (%.3f%%), largest channel difference %d", pass ? "PASS" : "FAIL",
                     page.name, c.differing, share * 100.0, c.largest);
        if (c.differing > 0)
            std::printf (", within x %d..%d, y %d..%d", c.box.getX(), c.box.getRight() - 1, c.box.getY(), c.box.getBottom() - 1);
        std::printf ("\n");
        if (! pass)
        {
            ++failures;
            writePng (image, outDir.getChildFile (juce::String (page.name) + "-actual.png"));
            writePng (c.diff, outDir.getChildFile (juce::String (page.name) + "-diff.png"));
            std::printf ("        the image and the differences are in %s\n", outDir.getFullPathName().toRawUTF8());
        }
    }

    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
