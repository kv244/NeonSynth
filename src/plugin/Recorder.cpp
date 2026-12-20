// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "plugin/Recorder.h"
#include <thread>

size_t Recorder::compiledSize() noexcept   { return sizeof (Recorder); }

bool Recorder::arm (double sampleRate)
{
    if (state.load() != State::idle || sampleRate <= 0.0)
        return false;

    // The previous take was collected (or cancelled) before "idle": nothing else holds the buffer.
    const int samples = maxSamplesFor (sampleRate);
    buffer = std::make_unique<juce::AudioBuffer<float>> (2, samples);
    destLeft  = buffer->getWritePointer (0);
    destRight = buffer->getWritePointer (1);
    capacity = samples;
    rate = sampleRate;
    silenceSamples = juce::jmax (1, juce::roundToInt (silenceSeconds * sampleRate));
    length.store (0);
    stopRequested.store (false);
    state.store (State::armed);   // publishes the buffer to the audio thread
    return true;
}

void Recorder::stop()
{
    auto expected = State::armed;
    if (state.compare_exchange_strong (expected, State::idle))
    {
        // A block that read "armed" before the swap may still be writing: wait for it (one block at most).
        while (busy.load())
            std::this_thread::yield();
        freeBuffer();
        return;
    }
    if (expected == State::recording || expected == State::tail)
        stopRequested.store (true);
}

std::unique_ptr<Recorder::Take> Recorder::collect()
{
    if (state.load() != State::take)
        return nullptr;

    auto t = std::make_unique<Take>();
    t->numSamples = length.load();
    if (buffer != nullptr)
    {
        // A copy of the samples taken, not a move of the whole buffer: the take owns plain,
        // freshly sized storage (moving the 1:00 buffer crashed on MSVC builds).
        t->audio.setSize (2, juce::jmax (1, t->numSamples));
        for (int ch = 0; ch < 2; ++ch)
            t->audio.copyFrom (ch, 0, *buffer, ch, 0, t->numSamples);
    }
    t->sampleRate = rate;
    freeBuffer();
    state.store (State::idle);
    return t;
}

void Recorder::audioStopped() noexcept
{
    // No block runs now, so the audio thread's transitions cannot race this one.
    auto s = state.load();
    if (s == State::recording || s == State::tail)
        state.compare_exchange_strong (s, State::take);
}

void Recorder::audioStarting (double sampleRate)
{
    audioStopped();
    if (state.load() == State::armed && ! juce::exactlyEqual (sampleRate, rate) && sampleRate > 0.0)
    {
        stop();          // armed: frees the buffer at the old rate
        arm (sampleRate);
    }
}

void Recorder::freeBuffer()
{
    buffer.reset();
    destLeft = destRight = nullptr;
    capacity = 0;
}

void Recorder::process (const float* left, const float* right, int numSamples,
                        const juce::MidiBuffer& played, bool sequencerStarted) noexcept
{
    busy.store (true);   // before the state is read: see the class comment
    auto s = state.load();
    int from = 0;

    if (s == State::armed)
    {
        // The first note-on the synth plays in this block, read from the raw bytes (a MidiMessage
        // could allocate for a long SysEx). The buffer is sorted by time.
        constexpr juce::uint8 statusMask = 0xf0, noteOnStatus = 0x90;
        int start = -1;
        for (const auto meta : played)
            if (meta.numBytes >= 3 && (meta.data[0] & statusMask) == noteOnStatus && meta.data[2] != 0)
            {
                start = meta.samplePosition;
                break;
            }
        if (start < 0 && sequencerStarted)
            start = 0;

        if (start >= 0)
        {
            auto expected = State::armed;
            if (state.compare_exchange_strong (expected, State::recording))   // fails only if cancelled meanwhile
            {
                s = State::recording;
                from = juce::jlimit (0, numSamples, start);
            }
            else
                s = expected;
        }
    }
    const auto current = s;   // what the state holds now

    if (s == State::recording || s == State::tail)
    {
        if (stopRequested.exchange (false))
        {
            if (s == State::recording)
            {
                s = State::tail;
                silentRun = 0;
            }
            else
                s = State::take;   // Stop again: the tail is cut here
        }

        int written = length.load (std::memory_order_relaxed);
        if (s == State::recording)
        {
            const int n = juce::jmin (numSamples - from, capacity - written);
            if (n > 0)
            {
                std::copy (left + from, left + from + n, destLeft + written);
                std::copy (right + from, right + from + n, destRight + written);
                written += n;
            }
        }
        else if (s == State::tail)
        {
            for (int i = from; i < numSamples && written < capacity; ++i)
            {
                destLeft[written]  = left[i];
                destRight[written] = right[i];
                ++written;
                silentRun = (std::abs (left[i]) < silenceLevel && std::abs (right[i]) < silenceLevel) ? silentRun + 1 : 0;
                if (silentRun >= silenceSamples)
                {
                    s = State::take;
                    break;
                }
            }
        }
        if (written >= capacity)
            s = State::take;   // the 1:00 limit, cut at exactly maxSeconds of samples
        length.store (written, std::memory_order_release);

        if (s != current)
            state.store (s);   // recording and tail are the audio thread's alone: no one else changes them
    }

    busy.store (false);
}
