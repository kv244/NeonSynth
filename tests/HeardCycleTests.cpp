// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    v1.17.3: the SHAPE strip's HEARD trace (plugin/HeardCycle.h and its tap in the voice).

    The tap alone:
      - nothing is published before the first whole cycle (the one in progress when it starts
        is partial), then one frame per cycle, each bin the mean of the samples whose phase fell in it;
      - a period shorter than 256 samples leaves empty bins as NaN, never a stale value;
      - restart() drops the cycle in progress.
    Through the processor:
      - the audio is bit-identical with the tap wanted and not, on every source, with RING, DRIVE,
        resonance, FEEDBACK, NAIVE and a chord sounding (the tap only reads);
      - with the tap not wanted no frame is published;
      - a sine at full velocity, filter off, arrives at true scale: bin k is sin (2 pi (k + 0.5) / 256)
        within 0.02, so it lies on the SHAPE strip's built sine;
      - a resonant low-pass on a saw changes the frame (the bright trace differs from the built one)
        and RING MIX 0 vs 100 changes it, while the strip's built cycle (the parameters) is the same;
      - Sample and Granular voices are never tapped.
    Review cases: notes inside one block, comb tails, AT -> AMP muting (block choice, fallback claims
    and the Random levels SHAPE draws).

    Build with CMake:  cmake -B build -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target HeardCycleTests
    Run the resulting HeardCycleTests executable; it exits non-zero on failure.
*/
#include "plugin/NeonSynthProcessor.h"
#include "plugin/HeardCycle.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <vector>

namespace
{
    int failures = 0;

    void check (bool condition, const char* what)
    {
        std::printf ("  %s  %s\n", condition ? "PASS" : "FAIL", what);
        if (! condition)
            ++failures;
    }

    constexpr double rate = 48000.0;
    constexpr float twoPi = juce::MathConstants<float>::twoPi;

    //==========================================================================
    void tapAlone()
    {
        std::printf ("The tap alone\n");
        auto tap = std::make_unique<HeardCycle>();
        HeardCycle::Frame frame;

        // A period of 1000 samples, starting half-way through a cycle.
        constexpr int period = 1000;
        float phase = 0.5f;
        const auto run = [&] (int samples)
        {
            for (int i = 0; i < samples; ++i)
            {
                tap->write (std::sin (twoPi * phase), phase);
                phase += 1.0f / (float) period;
                if (phase >= 1.0f)
                    phase -= 1.0f;
            }
        };

        run (period / 2 + 10);   // the partial cycle, then 10 samples of the first whole one
        check (! tap->read (frame), "nothing before the first whole cycle");
        run (period);
        check (tap->read (frame) && frame.serial == 1, "one frame after the first whole cycle");
        check (! tap->read (frame), "a frame is read once");

        float worst = 0.0f;
        for (int k = 0; k < HeardCycle::numBins; ++k)
            worst = std::max (worst, std::abs (frame.values[(size_t) k] - std::sin (twoPi * ((float) k + 0.5f) / (float) HeardCycle::numBins)));
        check (worst < 0.01f, "each bin is the mean of its samples: a sine within 0.01");

        run (3 * period);
        check (tap->read (frame) && frame.serial == 4, "a slow reader gets the newest frame (cycle 4)");

        // A 100-sample period: at most 100 of the 256 bins are filled, the rest NaN.
        tap->restart();
        phase = 0.0f;
        for (int i = 0; i < 350; ++i)
        {
            tap->write (1.0f, phase);
            phase += 0.01f;
            if (phase >= 1.0f)
                phase -= 1.0f;
        }
        int filled = 0, nan = 0;
        if (tap->read (frame))
            for (float v : frame.values)
                (std::isnan (v) ? nan : filled) += 1;
        check (filled > 90 && filled <= 101 && nan == HeardCycle::numBins - filled, "a short period leaves its empty bins NaN");

        // restart() drops the cycle in progress: the next frame comes only after a whole new cycle.
        tap->restart();
        phase = 0.3f;
        for (int i = 0; i < 80; ++i)
        {
            tap->write (0.0f, phase);
            phase = std::fmod (phase + 0.01f, 1.0f);
        }
        check (! tap->read (frame), "after restart(), the partial cycle is not published");
    }

    //==========================================================================
    void setParameter (juce::AudioProcessor& p, const juce::String& id, float value)
    {
        for (auto* param : p.getParameters())
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param); ranged != nullptr && ranged->getParameterID() == id)
                ranged->setValueNotifyingHost (ranged->convertTo0to1 (value));
    }

    struct Render
    {
        std::vector<float> left, right;
        std::vector<HeardCycle::Frame> frames;
    };

    /** `seconds` of the notes through a fresh processor, the tap wanted or not, reading frames each block. */
    Render render (const std::function<void (NeonSynthProcessor&)>& configure, const std::vector<int>& notes,
                   bool wanted, double seconds = 0.6, int velocity = 127)
    {
        auto p = std::make_unique<NeonSynthProcessor>();
        setParameter (*p, "sustain", 1.0f);
        configure (*p);
        constexpr int blockSize = 256;
        p->setRateAndBufferSizeDetails (rate, blockSize);
        p->prepareToPlay (rate, blockSize);
        p->setHeardCycleWanted (wanted);

        Render r;
        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi;
        HeardCycle::Frame frame;
        for (juce::int64 start = 0; start < (juce::int64) (seconds * rate); start += blockSize)
        {
            midi.clear();
            if (start == 0)
                for (int n : notes)
                    midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) velocity), 0);
            p->processBlock (buffer, midi);
            r.left.insert (r.left.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + blockSize);
            r.right.insert (r.right.end(), buffer.getReadPointer (1), buffer.getReadPointer (1) + blockSize);
            if (p->readHeardCycle (frame))
                r.frames.push_back (frame);
        }
        p->releaseResources();
        return r;
    }

    bool identical (const std::vector<float>& a, const std::vector<float>& b)
    {
        return a.size() == b.size() && std::memcmp (a.data(), b.data(), a.size() * sizeof (float)) == 0;
    }

    float distance (const HeardCycle::Frame& a, const HeardCycle::Frame& b)
    {
        float most = 0.0f;
        for (size_t k = 0; k < a.values.size(); ++k)
            if (std::isfinite (a.values[k]) && std::isfinite (b.values[k]))
                most = std::max (most, std::abs (a.values[k] - b.values[k]));
        return most;
    }

    void throughProcessor()
    {
        std::printf ("Through the processor\n");

        const char* sources[] = { "Oscillator", "Sample", "Granular", "Random" };
        for (int source = 0; source < 4; ++source)
        {
            const auto busy = [source] (NeonSynthProcessor& p)
            {
                setParameter (p, "source", (float) source);
                setParameter (p, "waveform", 3.0f);
                setParameter (p, "filterRes", 80.0f);
                setParameter (p, "filterDrive", 60.0f);
                setParameter (p, "ringMix", 60.0f);
                setParameter (p, "ringRatio", 1.41f);
                setParameter (p, "naive", 1.0f);
                setParameter (p, "fbDelay", 30.0f);
                setParameter (p, "lfoPitch", 0.5f);
            };
            const auto off = render (busy, { 40, 52, 55, 59 }, false);
            const auto on  = render (busy, { 40, 52, 55, 59 }, true);
            char what[160];
            std::snprintf (what, sizeof (what), "%s: the audio is bit-identical with the tap on and off", sources[source]);
            check (identical (off.left, on.left) && identical (off.right, on.right), what);
            std::snprintf (what, sizeof (what), "%s: %s", sources[source], source == 1 || source == 2 ? "never tapped" : "frames arrive");
            check ((source == 1 || source == 2) ? on.frames.empty() : on.frames.size() > 10, what);
            check (off.frames.empty(), "  ... and none with the tap not wanted");
        }

        // True scale: a full-velocity sine with the filter off lies on the built sine.
        const auto plainSine = [] (NeonSynthProcessor& p)
        {
            setParameter (p, "waveform", 0.0f);
            setParameter (p, "filterEnabled", 0.0f);
            setParameter (p, "attack", 0.001f);
        };
        const auto sine = render (plainSine, { 57 }, true);
        float worst = 1.0f;
        if (! sine.frames.empty())
        {
            worst = 0.0f;
            const auto& last = sine.frames.back();
            for (int k = 0; k < HeardCycle::numBins; ++k)
                if (std::isfinite (last.values[(size_t) k]))
                    worst = std::max (worst, std::abs (last.values[(size_t) k] - std::sin (twoPi * ((float) k + 0.5f) / (float) HeardCycle::numBins)));
        }
        char what[160];
        std::snprintf (what, sizeof (what), "a full-velocity sine, filter off, arrives at true scale (worst bin %.4f, under 0.02)", worst);
        check (worst < 0.02f, what);

        // The filter and the ring change the bright trace; the built cycle's parameters are the same.
        const auto saw = [] (float cutoff, float resonance, float ring)
        {
            return [=] (NeonSynthProcessor& p)
            {
                setParameter (p, "waveform", 3.0f);
                setParameter (p, "filterEnabled", 1.0f);
                setParameter (p, "cutoff", cutoff);
                setParameter (p, "filterRes", resonance);
                setParameter (p, "ringRatio", 2.0f);
                setParameter (p, "ringMix", ring);
            };
        };
        const auto open   = render (saw (20000.0f, 0.0f, 0.0f), { 45 }, true);
        const auto closed = render (saw (400.0f, 90.0f, 0.0f), { 45 }, true);
        const auto ringed = render (saw (20000.0f, 0.0f, 100.0f), { 45 }, true);
        const bool all = ! open.frames.empty() && ! closed.frames.empty() && ! ringed.frames.empty();
        check (all && distance (open.frames.back(), closed.frames.back()) > 0.3f, "a resonant low-pass changes the HEARD cycle of a saw");
        check (all && distance (open.frames.back(), ringed.frames.back()) > 0.3f, "RING MIX 100 changes it too");
    }

    /** Frames from a fresh processor fed `events (midi, blockStart)` per block, with the tap wanted. */
    std::vector<HeardCycle::Frame> framesOf (const std::function<void (NeonSynthProcessor&)>& configure,
                                             const std::function<void (juce::MidiBuffer&, juce::int64)>& events,
                                             double seconds, int blockSize, std::vector<juce::int64>* frameBlocks = nullptr)
    {
        auto p = std::make_unique<NeonSynthProcessor>();
        setParameter (*p, "sustain", 1.0f);
        configure (*p);
        p->setRateAndBufferSizeDetails (rate, blockSize);
        p->prepareToPlay (rate, blockSize);
        p->setHeardCycleWanted (true);
        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi;
        HeardCycle::Frame frame;
        std::vector<HeardCycle::Frame> frames;
        for (juce::int64 start = 0; start < (juce::int64) (seconds * rate); start += blockSize)
        {
            midi.clear();
            events (midi, start);
            p->processBlock (buffer, midi);
            if (p->readHeardCycle (frame))
            {
                frames.push_back (frame);
                if (frameBlocks != nullptr)
                    frameBlocks->push_back (start);
            }
        }
        p->releaseResources();
        return frames;
    }

    float peakOf (const HeardCycle::Frame& f)
    {
        float most = 0.0f;
        for (float v : f.values)
            if (std::isfinite (v))
                most = std::max (most, std::abs (v));
        return most;
    }

    void reviewCases()
    {
        std::printf ("Edge cases (Devin's review of PR 107)\n");

        // A 25 ms note with a 5 ms release, on and off inside one 2048-sample block, no voice before it.
        const auto shortNote = framesOf ([] (NeonSynthProcessor& p) { setParameter (p, "waveform", 0.0f); setParameter (p, "release", 0.005f); },
                                         [] (juce::MidiBuffer& midi, juce::int64 start)
                                         {
                                             if (start == 2048)
                                             {
                                                 midi.addEvent (juce::MidiMessage::noteOn (1, 69, (juce::uint8) 127), 0);
                                                 midi.addEvent (juce::MidiMessage::noteOff (1, 69), 1200);
                                             }
                                         }, 0.2, 2048);
        check (! shortNote.empty(), "a note that starts and ends inside one host block is shown (it claims the tap)");

        // The comb rings on after the amp envelope: HEARD follows the tail instead of freezing.
        std::vector<juce::int64> blocks;
        const auto tail = framesOf ([] (NeonSynthProcessor& p)
                                    {
                                        setParameter (p, "waveform", 3.0f);
                                        setParameter (p, "release", 0.01f);
                                        setParameter (p, "fbDelay", 95.0f);
                                    },
                                    [] (juce::MidiBuffer& midi, juce::int64 start)
                                    {
                                        if (start == 0)   midi.addEvent (juce::MidiMessage::noteOn (1, 45, (juce::uint8) 127), 0);
                                        if (start == 256LL * 40) midi.addEvent (juce::MidiMessage::noteOff (1, 45), 0);
                                    }, 1.0, 256, &blocks);
        int afterRelease = 0;
        for (auto b : blocks)
            if (b > 256LL * 40 + 4800)   // 0.1 s after the key, long after the 10 ms release
                ++afterRelease;
        check (afterRelease > 5, "a feedback comb's tail after the amp release keeps feeding HEARD");

        // AT -> AMP 100%: a held low key without pressure is silent, so the pressed higher key is shown.
        const auto pressed = framesOf ([] (NeonSynthProcessor& p)
                                       {
                                           setParameter (p, "waveform", 0.0f);
                                           setParameter (p, "filterEnabled", 0.0f);
                                           setParameter (p, "atAmp", 100.0f);
                                       },
                                       [] (juce::MidiBuffer& midi, juce::int64 start)
                                       {
                                           if (start == 0)
                                           {
                                               midi.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 127), 0);
                                               midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 127), 0);
                                           }
                                           midi.addEvent (juce::MidiMessage::aftertouchChange (1, 60, 127), 0);
                                       }, 0.6, 256);
        check (! pressed.empty() && peakOf (pressed.back()) > 0.5f, "with AT -> AMP, the pressed higher key is shown, not the silent low one");

        // AT -> AMP 100%, a key held with pressure that then lets go of it (and is released, the comb
        // ringing on): the muted voice must not claim the tap in long blocks, so HEARD goes.
        std::vector<juce::int64> mutedBlocks;
        framesOf ([] (NeonSynthProcessor& p)
                  {
                      setParameter (p, "waveform", 3.0f);
                      setParameter (p, "release", 0.01f);
                      setParameter (p, "fbDelay", 95.0f);
                      setParameter (p, "atAmp", 100.0f);
                  },
                  [] (juce::MidiBuffer& midi, juce::int64 start)
                  {
                      if (start == 0)
                          midi.addEvent (juce::MidiMessage::noteOn (1, 57, (juce::uint8) 127), 0);
                      midi.addEvent (juce::MidiMessage::aftertouchChange (1, 57, start < 2048LL * 5 ? 127 : 0), 0);
                      if (start == 2048LL * 8)
                          midi.addEvent (juce::MidiMessage::noteOff (1, 57), 0);
                  }, 1.5, 2048, &mutedBlocks);
        int whileMuted = 0, beforeMute = 0;
        for (auto b : mutedBlocks)
            (b < 2048LL * 5 ? beforeMute : (b > 2048LL * 7 ? whileMuted : beforeMute)) += 1;
        check (beforeMute > 0, "with pressure, the key is shown in 2048-sample blocks");
        check (whileMuted == 0, "once AT -> AMP mutes it (held, then its comb tail), a voice no longer claims the tap");

        // Random, AT -> AMP 100%, C3 and C4 held, pressure on C4 only: the built SHAPE's random levels
        // come from the voice HEARD shows (C4), not from the silent C3.
        {
            auto p = std::make_unique<NeonSynthProcessor>();
            setParameter (*p, "sustain", 1.0f);
            setParameter (*p, "source", 3.0f);
            setParameter (*p, "atAmp", 100.0f);
            p->setRateAndBufferSizeDetails (rate, 256);
            p->prepareToPlay (rate, 256);
            p->setHeardCycleWanted (true);
            juce::AudioBuffer<float> buffer (2, 256);
            juce::MidiBuffer midi;
            for (int block = 0; block < 100; ++block)
            {
                midi.clear();
                if (block == 0)
                {
                    midi.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 127), 0);
                    midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 127), 0);
                }
                midi.addEvent (juce::MidiMessage::aftertouchChange (1, 60, 127), 0);
                p->processBlock (buffer, midi);
            }
            int randomVoices = 0;
            float shownHz = 0.0f;
            for (const auto& v : p->getVoiceViews())
                if (v.playingRandom.load())
                {
                    ++randomVoices;
                    shownHz = v.frequencyHz.load();
                }
            check (randomVoices == 1 && std::abs (shownHz - 261.63f) < 5.0f,
                   "Random with AT -> AMP: only the pressed C4 offers its levels to SHAPE, the voice HEARD shows");
            p->releaseResources();
        }
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;   // the processor's message-thread parts
    tapAlone();
    throughProcessor();
    reviewCases();
    std::printf (failures == 0 ? "All HeardCycle tests passed.\n" : "%d HeardCycle test(s) FAILED.\n", failures);
    return failures == 0 ? 0 : 1;
}
