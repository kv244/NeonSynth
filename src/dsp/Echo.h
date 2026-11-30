// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>

/**
    @file Echo.h

    v1.15.0 "Space": the echo (a stereo delay), after the chorus on the summed voices.

    TIME in ms (SYNC off) or one of nine divisions of the tempo (SYNC on); FEEDBACK up to 95%
    through a TONE low-pass and a soft clipper in the loop, so each repeat is darker and any
    setting dies away; PING-PONG sends each repeat to the other side. The delay line is
    allocated in prepare() for the longest echo (a 1/2 note at 40 BPM, 3 s); TIME glides when
    the tempo or the knob moves. MIX 0 skips the stage: the processor does not call process()
    while isActive() is false.

    (P0 interface; agent F fills in the DSP.)
*/
struct EchoSettings
{
    bool  sync      = true;     // ECHO SYNC: TIME from the division and the tempo
    int   division  = 4;        // ECHO DIVISION, an index into Echo::divisionBeats (4 = 1/8 dotted)
    float timeMs    = 350.0f;   // ECHO TIME, 1..2000 ms, with SYNC off
    float feedback  = 0.35f;    // ECHO FEEDBACK, 0..0.95
    float toneHz    = 6000.0f;  // ECHO TONE, the loop's low-pass, 500 Hz..20 kHz
    bool  pingPong  = true;     // PING-PONG
    float mix       = 0.0f;     // ECHO MIX, 0..1: 0 skips the stage
};

class Echo
{
public:
    /** The divisions' lengths in beats, in the order of the echoDivision parameter's choices:
        1/2, 1/4 dotted, 1/4, 1/4T, 1/8 dotted, 1/8, 1/8T, 1/16 dotted, 1/16. */
    static constexpr std::array<double, 9> divisionBeats { 2.0, 1.5, 1.0, 2.0 / 3.0, 0.75, 0.5, 1.0 / 3.0, 0.375, 0.25 };
    static constexpr double minBpm = 40.0;                                    // the sequencer's slowest tempo
    static constexpr double maxDelaySeconds = 2.0 * 60.0 / minBpm;           // a 1/2 note at 40 BPM: 3 s
    static constexpr double maxTailSeconds = 10.0;                            // what the host is told (D8)
    static constexpr float  minTimeMs = 1.0f, maxTimeMs = 2000.0f;
    static constexpr float  maxFeedback = 0.95f;
    static constexpr float  minToneHz = 500.0f, maxToneHz = 20000.0f;

    void prepare (double newSampleRate) noexcept   { sampleRate = newSampleRate; reset(); }
    void reset() noexcept                          {}

    /** bpm: the host's tempo, or the Sequencer Tempo parameter without one (as the LFO). */
    void setSettings (const EchoSettings& s, double bpm) noexcept   { settings = s; tempo = bpm; }

    /** False at MIX 0 (once any fade to 0 has ended): the stage is skipped. */
    bool isActive() const noexcept   { return settings.mix > 0.0f; }

    /** In place, on the stereo pair. Audio thread; allocates nothing. */
    void process (float* left, float* right, int numSamples) noexcept
    {
        juce::ignoreUnused (left, right, numSamples);
    }

private:
    double sampleRate = 44100.0;
    double tempo = 120.0;
    EchoSettings settings;
};
