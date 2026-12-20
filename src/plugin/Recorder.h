// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <memory>

/**
    v1.18.2 "Record what you play" (Standalone only): the take, captured on the audio thread.

    The processor owns one only in the Standalone (a plug-in never creates it) and hands it the
    final output of every block, after GAIN, the clipper and A/B's trim, i.e. exactly what goes
    to the device. It only copies: the output is the same, sample for sample, with or without it.

      idle       nothing is held
      armed      Record was chosen: the take's buffer (maxSeconds of stereo at the session rate)
                 has been allocated on the message thread; the audio thread waits for the first
                 note-on the synth plays (keys, MIDI in, the sequencer, CHORD, HOLD) or for the
                 sequencer to start, and the take's sample 0 is that event's sample
      recording  every output sample is copied, up to maxSeconds (then: take)
      tail       after Stop: the release keeps recording until the output has stayed under
                 silenceLevel (-80 dBFS) for silenceSeconds, or maxSeconds is reached, or Stop
                 comes again (then the take ends at the start of the next block)
      take       complete: the audio thread no longer touches it; collect() hands it over

    Threads. The message thread arms (allocating first), asks for Stop (a flag the audio thread
    reads at its next block), cancels an armed recorder (frees the buffer) and collects the take.
    The audio thread makes every other transition. Nothing on the audio thread allocates, locks
    or does I/O. Cancelling while armed is the one place both threads could reach the buffer at
    once: the audio thread raises `busy` before it reads the state, and the message thread swaps
    the state to idle first and then waits for `busy` to drop (at most one block) before freeing,
    so a block that saw "armed" has finished with the buffer (both sides sequentially consistent).
*/
class Recorder
{
public:
    enum class State { idle, armed, recording, tail, take };

    static constexpr double maxSeconds     = 60.0;
    static constexpr double silenceSeconds = 0.1;
    static constexpr float  silenceLevel   = 1.0e-4f;   // -80 dBFS

    /** A finished take: `numSamples` stereo samples at `sampleRate` (the buffer may be longer). */
    struct Take
    {
        juce::AudioBuffer<float> audio;
        int numSamples = 0;
        double sampleRate = 0.0;
        double seconds() const noexcept   { return sampleRate > 0.0 ? (double) numSamples / sampleRate : 0.0; }
    };

    Recorder() = default;
    ~Recorder() = default;

    //==========================================================================
    // Message thread

    /** idle -> armed: allocates maxSeconds of stereo at `sampleRate`. False if not idle (or no rate). */
    bool arm (double sampleRate);

    /** armed: cancels (nothing kept, the buffer freed). recording: Stop (the tail rings out).
        tail: cuts the tail. Otherwise nothing. */
    void stop();

    /** take -> idle: the finished take, or nullptr if there is none. */
    std::unique_ptr<Take> collect();

    /** The audio has stopped (releaseResources, a new device): a take being recorded ends here. */
    void audioStopped() noexcept;

    /** The audio starts again at `sampleRate`: an armed recorder at another rate is armed again at this one. */
    void audioStarting (double sampleRate);

    State  getState() const noexcept            { return state.load(); }
    int    getNumSamples() const noexcept       { return length.load (std::memory_order_acquire); }
    int    getMaxSamples() const noexcept       { return capacity; }
    double getSampleRate() const noexcept       { return rate; }
    double getSecondsRecorded() const noexcept  { return rate > 0.0 ? (double) getNumSamples() / rate : 0.0; }

    /** maxSeconds of samples at `sampleRate`: exactly where the take is cut. */
    static int maxSamplesFor (double sampleRate) noexcept   { return juce::roundToInt (maxSeconds * sampleRate); }

    /** sizeof (Recorder) as Recorder.cpp sees it: a test compares it with its own (one layout everywhere). */
    static size_t compiledSize() noexcept;

    //==========================================================================
    // Audio thread

    /**
        One block of the final output (`right` may equal `left` for a mono bus), the MIDI the synth
        played in it, and whether the sequencer started in it (stopped before the block, running
        after; the take then starts at the block's first sample unless a note-on comes earlier).
    */
    void process (const float* left, const float* right, int numSamples,
                  const juce::MidiBuffer& played, bool sequencerStarted) noexcept;

private:
    void freeBuffer();

    std::atomic<State> state { State::idle };
    std::atomic<bool>  busy { false };
    std::atomic<bool>  stopRequested { false };
    std::atomic<int>   length { 0 };

    std::unique_ptr<juce::AudioBuffer<float>> buffer;   // set before "armed" is published, freed only when idle
    float* destLeft = nullptr;
    float* destRight = nullptr;
    int capacity = 0;
    double rate = 0.0;
    int silentRun = 0;          // audio thread: samples in a row under silenceLevel, in the tail
    int silenceSamples = 0;

    static_assert (std::atomic<State>::is_always_lock_free);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Recorder)
};
