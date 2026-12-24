// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

// The helpers PresetTests.cpp and PresetBarTests.cpp share (one PresetTests program; split in
// v1.17.1 so each file stays under the 50 KB rule): the failure count, check(), parameters, saved
// sessions, a test WAV, a host listener and the message loop.

#pragma once
#include "plugin/NeonSynthProcessor.h"
#include <cmath>
#include <cstdio>

namespace presettest
{
    inline int failures = 0;

    inline void check (bool condition, const juce::String& what)
    {
        std::printf ("  %s  %s\n", condition ? "PASS" : "FAIL", what.toRawUTF8());
        if (! condition)
            ++failures;
    }

    inline constexpr double testRate  = 48000.0;
    inline constexpr int    blockSize = 512;

    inline juce::RangedAudioParameter* findParameter (juce::AudioProcessor& p, const juce::String& id)
    {
        for (auto* param : p.getParameters())
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param); ranged != nullptr && ranged->getParameterID() == id)
                return ranged;
        return nullptr;
    }

    inline void setParameter (juce::AudioProcessor& p, const juce::String& id, float value)
    {
        if (auto* ranged = findParameter (p, id))
            ranged->setValueNotifyingHost (ranged->convertTo0to1 (value));
    }

    inline float plainValue (juce::AudioProcessor& p, const juce::String& id)
    {
        auto* ranged = findParameter (p, id);
        return ranged != nullptr ? ranged->convertFrom0to1 (ranged->getValue()) : std::nanf ("");
    }

    inline juce::MemoryBlock save (juce::AudioProcessor& p)
    {
        juce::MemoryBlock block;
        p.getStateInformation (block);
        return block;
    }

    /** A saved state as XML text, with the preset attributes taken off (what "the same session" means). */
    inline juce::String sessionText (juce::AudioProcessor& p)
    {
        const auto block = save (p);
        auto xml = juce::AudioProcessor::getXmlFromBinary (block.getData(), (int) block.getSize());
        if (xml == nullptr)
            return {};
        // The preset's own attributes, and the window's view settings (compared on their own),
        // whose order among the root's attributes depends on when they were set.
        for (const auto& id : { PresetManager::categoryId, PresetManager::presetId, PresetManager::programId,
                                juce::Identifier ("view"), juce::Identifier ("envelopeTab"), juce::Identifier ("scanlines") })
            xml->removeAttribute (id);
        return xml->toString();
    }

    /** A mono 24-bit WAV: a tone with a little noise. */
    inline void writeWav (const juce::File& file)
    {
        file.deleteFile();
        juce::WavAudioFormat wav;
        std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::FileOutputStream> (file);
        auto writer = wav.createWriterFor (out, juce::AudioFormatWriterOptions{}.withSampleRate (testRate).withNumChannels (1).withBitsPerSample (24));
        juce::Random random (3);
        juce::AudioBuffer<float> b (1, (int) (0.3 * testRate));
        for (int i = 0; i < b.getNumSamples(); ++i)
            b.setSample (0, i, 0.05f * (random.nextFloat() * 2.0f - 1.0f)
                               + 0.4f * (float) std::sin (juce::MathConstants<double>::twoPi * 330.0 * i / testRate));
        writer->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    }

    /** Counts the host notifications a processor sends. */
    struct HostListener : juce::AudioProcessorListener
    {
        int programChanges = 0, stateChanges = 0;
        void audioProcessorParameterChanged (juce::AudioProcessor*, int, float) override {}
        void audioProcessorChanged (juce::AudioProcessor*, const ChangeDetails& details) override
        {
            programChanges += details.programChanged ? 1 : 0;
            stateChanges   += details.nonParameterStateChanged ? 1 : 0;
        }
    };

    /** Runs the message loop for 30 ms, and again while that was slow. When a message takes over 100 ms, JUCE's
        Linux queue leaves the rest for the next turn, and by then the 30 ms are over (seen in the ThreadSanitizer
        job: the host's notification had not come yet). Not longer than that on a quick machine: an open popup
        menu closes itself after 50 ms when no window has the focus. */
    inline void pumpMessages()
    {
        for (int turn = 0; turn < 20; ++turn)
        {
            const auto start = juce::Time::getMillisecondCounter();
            juce::MessageManager::getInstance()->runDispatchLoopUntil (30);
            if (juce::Time::getMillisecondCounter() - start < 100)
                return;
        }
    }

    // In PresetBarTests.cpp: the preset bar, its menu and its windows (an X display on Linux).
    void testPresetBar (const juce::File& dir);
    void testPresetBarFavourites (const juce::File& dir);   // v1.17.2
    void testPresetBarWindows (const juce::File& dir);
}
