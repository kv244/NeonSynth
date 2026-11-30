// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    Screenshot comparison (v1.14.0): the editor rendered to an image and compared with the
    reference PNGs in tests/screenshots, one per page (play.png, feedback.png, and fx.png since v1.15.0).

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
    On Linux it needs an X display, as EditorTests does (in CI: xvfb-run).
*/
#include "plugin/NeonSynthProcessor.h"
#include "gui/NeonSynthEditor.h"
#include <cstdio>

namespace
{
    constexpr int baseWidth = 1280, baseHeight = 860;   // the editor's design size, rendered at 100%

    // A pixel differs when a channel differs by more than this (0 to 255) ...
    constexpr int channelTolerance = 24;
    // ... and a page fails when more than this share of its pixels differ (0.05%: about 550 pixels).
    constexpr double maxDifferingShare = 0.0005;

    struct Page { const char* name; int index; int envelopeTab = 0; };
    // The page shown, as kept in the session ("page", see NeonSynthEditor). v1.15.0: FX, and PLAY
    // with the ENVELOPE panel's PITCH tab (at AMOUNT +24, DECAY 80 ms, so the curve shows).
    constexpr Page pages[] = { { "play", 0 }, { "feedback", 1 }, { "fx", 2 }, { "pitch", 0, 2 } };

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
        if (page.envelopeTab == 2)
            for (auto [id, value] : { std::pair { "pitchEnvAmount", 24.0f }, std::pair { "pitchEnvDecay", 80.0f } })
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
        else
        {
            std::printf ("usage: ScreenshotTests [--write] [--out DIR]\n");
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
