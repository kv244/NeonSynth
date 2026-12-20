// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <optional>
#include "state/PresetManager.h"

/**
    v1.18.2 Record what you play (Standalone): the take's files. A take is saved as
    <name>.wav, 24-bit stereo PCM at the session's sample rate, and, with "Save the preset too",
    <name>.neonpreset beside it (PresetManager::writeSnapshotFile, the preset bar's format), the
    sound as it was when the take ended. Default folder Documents/NeonSynth/Recordings (created on
    the first save); a folder chosen with CHANGE... is kept in the Standalone's settings file
    (update::Settings, "recordings-folder:"), never in a session or a preset.
*/
namespace takes
{
    inline constexpr int bitsPerSample = 24;
    inline constexpr int maxNameLength = 100;
    inline constexpr const char* wavExtension = ".wav";

    /** Documents/NeonSynth/Recordings. */
    juce::File defaultFolder();

    /** "NeonSynth 2026-12-20 14-03-22": the local time of the take's first sample ('-' for ':',
        so the name is legal on Windows too). */
    juce::String defaultName (juce::Time firstSample);

    /** The characters a file name cannot carry, removed (as File::createLegalFileName removes them). */
    juce::String legalName (const juce::String& typed);
    inline constexpr const char* illegalCharacters = "\"#@,;:<>*^|?\\/";

    /** `name`, or "name 2", "name 3" ... : the first whose .wav and .neonpreset are both free in
        `folder` (a take never overwrites a file). */
    juce::String freeName (const juce::File& folder, const juce::String& name);

    /** "0:42", "1:00" (whole seconds, rounded down). */
    juce::String formatMinutes (double seconds);

    /** "48 kHz", "44.1 kHz". */
    juce::String formatRate (double sampleRate);

    /** What a save did: ok, or a short reason for the strip ("disk full", "folder not writable"). */
    struct Result
    {
        bool ok = false;
        juce::String reason;
        juce::File wav, preset;   // preset: a default File when none was written
    };

    /**
        Writes channels 0 and 1 of `audio` (numSamples of them) as `wav`, and, when `preset` is
        given, the preset beside it with the same name. Any thread except the audio thread (the
        editor runs it on a thread of its own). A WAV that fails is deleted again, and so is its preset.
    */
    Result write (const juce::AudioBuffer<float>& audio, int numSamples, double sampleRate, const juce::File& wav,
                  const PresetManager::Snapshot* preset);
}
