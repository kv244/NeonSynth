// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "state/TakeFiles.h"

namespace takes
{
juce::File defaultFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("NeonSynth").getChildFile ("Recordings");
}

juce::String defaultName (juce::Time firstSample)
{
    return "NeonSynth " + firstSample.formatted ("%Y-%m-%d %H-%M-%S");
}

juce::String legalName (const juce::String& typed)
{
    return typed.removeCharacters (illegalCharacters).substring (0, maxNameLength);
}

juce::String freeName (const juce::File& folder, const juce::String& name)
{
    const auto taken = [&folder] (const juce::String& candidate)
    {
        return folder.getChildFile (candidate + wavExtension).exists()
            || folder.getChildFile (candidate + PresetManager::fileExtension).exists();
    };
    if (! taken (name))
        return name;
    for (int n = 2;; ++n)
        if (const auto candidate = name + " " + juce::String (n); ! taken (candidate))
            return candidate;
}

juce::String formatMinutes (double seconds)
{
    const int whole = juce::jmax (0, (int) std::floor (seconds + 1.0e-9));
    return juce::String (whole / 60) + ":" + juce::String (whole % 60).paddedLeft ('0', 2);
}

juce::String formatRate (double sampleRate)
{
    const double khz = sampleRate / 1000.0;
    const bool whole = std::abs (khz - std::round (khz)) < 0.05;
    return (whole ? juce::String (juce::roundToInt (khz)) : juce::String (khz, 1)) + " kHz";
}

namespace
{
    /** Why a write failed, in the strip's words. */
    juce::String reasonFor (const juce::File& folder, juce::int64 bytesNeeded)
    {
        if (! folder.isDirectory() || ! folder.hasWriteAccess())
            return "folder not writable";
        const auto bytesFree = folder.getBytesFreeOnVolume();
        if (bytesFree > 0 && bytesFree < bytesNeeded)
            return "disk full";
        return "could not write";
    }
}

Result write (const juce::AudioBuffer<float>& audio, int numSamples, double sampleRate, const juce::File& wav,
              const PresetManager::Snapshot* preset)
{
    Result result;
    result.wav = wav;
    const auto folder = wav.getParentDirectory();
    const auto bytesNeeded = (juce::int64) numSamples * 2 * (bitsPerSample / 8) + 1024;
    if (! folder.createDirectory() || ! folder.hasWriteAccess())
    {
        result.reason = "folder not writable";
        return result;
    }

    bool written = false;
    {
        std::unique_ptr<juce::OutputStream> out = std::make_unique<juce::FileOutputStream> (wav);
        if (static_cast<juce::FileOutputStream*> (out.get())->openedOk())
        {
            juce::WavAudioFormat format;
            auto writer = format.createWriterFor (out, juce::AudioFormatWriterOptions{}
                                                           .withSampleRate (sampleRate)
                                                           .withNumChannels (2)
                                                           .withBitsPerSample (bitsPerSample));
            if (writer != nullptr && audio.getNumChannels() >= 2 && numSamples <= audio.getNumSamples())
            {
                const float* channels[] = { audio.getReadPointer (0), audio.getReadPointer (1) };
                written = writer->writeFromFloatArrays (channels, 2, numSamples) && writer->flush();
            }
            writer.reset();   // closes the file: its header gets the final sizes
        }
    }
    if (! written)
    {
        wav.deleteFile();
        result.reason = reasonFor (folder, bytesNeeded);
        return result;
    }

    if (preset != nullptr)
    {
        juce::String error;
        const auto file = wav.withFileExtension (PresetManager::fileExtension);
        if (! PresetManager::writeSnapshotFile (*preset, file, error))
        {
            wav.deleteFile();
            file.deleteFile();
            result.reason = reasonFor (folder, juce::int64 { 64 } * 1024);
            return result;
        }
        result.preset = file;
    }

    result.ok = true;
    return result;
}
}
