// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    v1.16.5 "Movement": the grain cloud's SIZE SPREAD, PAN SPREAD, FREEZE and SCAN SYNC through
    the whole processor (the cloud alone is in GranularTests):
      - PAN SPREAD 100% makes the two channels differ, keeps the level, stays finite on a mono bus;
      - turning PAN SPREAD up under a held note (the voice switching to its stereo path) does not click;
      - the telemetry for the GRAIN page: each grain's place and length, the scan head;
      - FREEZE holds the head through the processor, POSITION still moves it;
      - WIDTH moved under a held note glides the cloud's place as it does a mono voice, at any block size;
      - a voice taken from a PAN SPREAD cloud for an Oscillator note gets its pan back, without a click.
    That every default renders exactly as v1.16.2 is checked by tests/compare_versions.py and by
    GranularTests (the generator never called at spreads 0).

    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target GrainMovementTests
*/
#include "plugin/NeonSynthProcessor.h"
#include <cmath>
#include <cstdio>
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
    constexpr int blockSize = 256;

    void setParameter (juce::AudioProcessor& p, const juce::String& id, float value)
    {
        for (auto* param : p.getParameters())
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param); ranged != nullptr && ranged->getParameterID() == id)
                ranged->setValueNotifyingHost (ranged->convertTo0to1 (value));
    }

    std::unique_ptr<NeonSynthProcessor> granular (int channels = 2)
    {
        auto p = std::make_unique<NeonSynthProcessor>();
        p->setPlayConfigDetails (0, channels, rate, blockSize);
        setParameter (*p, "source", 2.0f);
        setParameter (*p, "sustain", 1.0f);
        setParameter (*p, "grSpray", 1.0f);   // the whole pad: grains as unlike as the pad allows
        p->prepareToPlay (rate, blockSize);
        return p;
    }

    /** Renders `blocks` blocks, the note-on in the first; `each` runs before every block. */
    template <typename Each>
    juce::AudioBuffer<float> play (NeonSynthProcessor& p, int note, int blocks, Each each, int channels = 2)
    {
        juce::AudioBuffer<float> out (channels, blocks * blockSize), buffer (channels, blockSize);
        for (int b = 0; b < blocks; ++b)
        {
            juce::MidiBuffer midi;
            if (b == 0)
                midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0);
            each (b);
            buffer.clear();
            p.processBlock (buffer, midi);
            for (int c = 0; c < channels; ++c)
                out.copyFrom (c, b * blockSize, buffer, c, 0, blockSize);
        }
        return out;
    }

    /** Renders `total` samples in blocks of `blockLength` (prepared for it), the note-on at sample 0;
        `each` runs before every block with the block's first sample. */
    template <typename Each>
    juce::AudioBuffer<float> playIn (NeonSynthProcessor& p, int note, int total, int blockLength, Each each)
    {
        p.prepareToPlay (rate, blockLength);
        juce::AudioBuffer<float> out (2, total), buffer (2, blockLength);
        for (int start = 0; start < total; start += blockLength)
        {
            juce::MidiBuffer midi;
            if (start == 0)
                midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0);
            each (start, midi);
            buffer.clear();
            p.processBlock (buffer, midi);
            for (int c = 0; c < 2; ++c)
                out.copyFrom (c, start, buffer, c, 0, juce::jmin (blockLength, total - start));
        }
        return out;
    }

    double power (const juce::AudioBuffer<float>& x, int from)
    {
        double sum = 0.0;
        for (int c = 0; c < x.getNumChannels(); ++c)
            for (int i = from; i < x.getNumSamples(); ++i)
                sum += (double) x.getSample (c, i) * x.getSample (c, i);
        return sum / (double) (x.getNumChannels() * (x.getNumSamples() - from));
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    char what[240];
    constexpr int seconds4 = (int) (4.0 * rate) / blockSize;
    constexpr int settle = (int) (0.5 * rate);

    std::printf ("PAN SPREAD through the processor\n");
    {
        auto mono = granular();
        const auto centred = play (*mono, 60, seconds4, [] (int) {});
        auto wide = granular();
        setParameter (*wide, "grPanSpread", 100.0f);
        const auto spread = play (*wide, 60, seconds4, [] (int) {});

        double difference = 0.0, sum = 0.0;
        bool finite = true;
        for (int i = settle; i < spread.getNumSamples(); ++i)
        {
            const double l = spread.getSample (0, i), r = spread.getSample (1, i);
            difference += (l - r) * (l - r);
            sum += (l + r) * (l + r);
            finite = finite && std::isfinite (l) && std::isfinite (r);
        }
        const double sideToMid = 10.0 * std::log10 (difference / sum);
        std::snprintf (what, sizeof (what), "PAN SPREAD 100%%: the channels differ (side %.1f dB under mid; 0%% at C4: identical channels)", -sideToMid);
        bool identical = true;
        for (int i = 0; i < centred.getNumSamples(); ++i)
            identical = identical && centred.getSample (0, i) == centred.getSample (1, i);
        check (finite && sideToMid > -12.0 && identical, what);

        const double levelChange = 10.0 * std::log10 (power (spread, settle) / power (centred, settle));
        std::snprintf (what, sizeof (what), "PAN SPREAD 100%% keeps the level of the cloud (%+.2f dB against 0%%)", levelChange);
        check (std::abs (levelChange) < 1.5, what);

        auto monoBus = granular (1);
        setParameter (*monoBus, "grPanSpread", 100.0f);
        const auto one = play (*monoBus, 67, seconds4 / 2, [] (int) {}, 1);
        bool oneFinite = true;
        double onePeak = 0.0;
        for (int i = 0; i < one.getNumSamples(); ++i)
        {
            oneFinite = oneFinite && std::isfinite (one.getSample (0, i));
            onePeak = std::max (onePeak, (double) std::abs (one.getSample (0, i)));
        }
        check (oneFinite && onePeak > 0.01, "PAN SPREAD on a mono bus: finite, and it sounds");
    }

    std::printf ("Turning PAN SPREAD up under a held note\n");
    {
        // The voice switches to its stereo path at the first block with PAN SPREAD above 0, with
        // the filter's state split between mid and side: the sample-to-sample step there is no
        // bigger than the cloud's own. A low cutoff with resonance keeps a lot in the filter's state.
        for (const int note : { 60, 76 })
        {
            auto p = granular();
            setParameter (*p, "cutoff", 400.0f);
            setParameter (*p, "filterRes", 60.0f);
            constexpr int switchBlock = 200;
            const auto out = play (*p, note, 300, [&p] (int b) { if (b == switchBlock) setParameter (*p, "grPanSpread", 50.0f); });
            const auto largestStep = [&out] (int from, int to)
            {
                double largest = 0.0;
                for (int c = 0; c < 2; ++c)
                    for (int i = from + 1; i < to; ++i)
                        largest = std::max (largest, (double) std::abs (out.getSample (c, i) - out.getSample (c, i - 1)));
                return largest;
            };
            const double before = largestStep (100 * blockSize, switchBlock * blockSize);
            const double at = largestStep (switchBlock * blockSize - 4, switchBlock * blockSize + 64);
            std::snprintf (what, sizeof (what), "note %d (voice pan %s): the step where the stereo path starts (%.5f) is within the cloud's own (%.5f)",
                           note, note == 60 ? "centre" : "right", at, before);
            check (at <= before * 1.05, what);
        }
    }

    std::printf ("The GRAIN page's telemetry, and FREEZE\n");
    {
        auto p = granular();
        setParameter (*p, "grPanSpread", 100.0f);
        setParameter (*p, "grSizeSpread", 50.0f);
        setParameter (*p, "grSize", 100.0f);
        float lowest = 1.0f, highest = -1.0f, shortest = 1.0f, longest = 0.0f;
        play (*p, 60, seconds4 / 2, [&] (int)
        {
            for (const auto& v : p->getVoiceViews())
                for (size_t g = 0; g < v.grainPositions.size(); ++g)
                    if (v.grainPositions[g].load() >= 0.0f)
                    {
                        lowest   = std::min (lowest,   v.grainPans[g].load());
                        highest  = std::max (highest,  v.grainPans[g].load());
                        shortest = std::min (shortest, v.grainSizes[g].load());
                        longest  = std::max (longest,  v.grainSizes[g].load());
                    }
        });
        std::snprintf (what, sizeof (what), "each grain's place (%.2f .. %.2f) and length (%.0f .. %.0f ms) reach the view", lowest, highest, shortest * 1000.0f, longest * 1000.0f);
        check (lowest < -0.6f && highest > 0.6f && shortest >= 0.0499f && longest <= 0.1501f && longest - shortest > 0.05f, what);

        auto f = granular();
        setParameter (*f, "grScan", 1.0f);
        setParameter (*f, "grFreeze", 1.0f);
        std::vector<float> heads;
        play (*f, 60, seconds4 / 2, [&] (int b)
        {
            if (b == seconds4 / 4)
                setParameter (*f, "grPos", 0.8f);
            heads.push_back (f->getVoiceViews()[0].grainHead.load());
        });
        const float early = heads[10], beforeMove = heads[(size_t) seconds4 / 4], afterMove = heads.back();
        std::snprintf (what, sizeof (what), "FREEZE holds the head with SCAN at +1 (%.3f, then %.3f), POS moves it (%.3f)", early, beforeMove, afterMove);
        check (early == beforeMove && std::abs (early - 0.5f) < 1.0e-4f && std::abs (afterMove - 0.8f) < 1.0e-4f, what);
    }


    std::printf ("WIDTH under a held PAN SPREAD note, and a voice taken from the cloud\n");
    {
        // The stereo cloud's grains carry the voice's pan, so WIDTH's 20 ms glide must reach
        // them inside a block: a 4096-sample block (85 ms) renders as 32-sample blocks do.
        constexpr int changeAt = 12 * 4096, total = 16 * 4096;
        const auto render = [] (int blockLength)
        {
            auto p = granular();
            setParameter (*p, "grPanSpread", 50.0f);
            setParameter (*p, "width", 1.0f);
            return playIn (*p, 76, total, blockLength, [&p] (int start, juce::MidiBuffer&)
            {
                if (start == changeAt)
                    setParameter (*p, "width", 0.0f);
            });
        };
        const auto big = render (4096), small = render (32);
        const auto relativeDifference = [&] (int from, int to)
        {
            double difference = 0.0, sum = 0.0;
            for (int c = 0; c < 2; ++c)
                for (int i = from; i < to; ++i)
                {
                    const double d = (double) big.getSample (c, i) - small.getSample (c, i);
                    difference += d * d;
                    sum += (double) small.getSample (c, i) * small.getSample (c, i);
                }
            return 10.0 * std::log10 (difference / sum + 1.0e-30);
        };
        const double before = relativeDifference (changeAt - 4096, changeAt), during = relativeDifference (changeAt, changeAt + 4096);
        std::snprintf (what, sizeof (what), "WIDTH 100%% -> 0 at note 76: 4096-sample blocks match 32-sample blocks (difference %.1f dB under the signal; %.1f dB before the move)",
                       -during, -before);
        check (during < -40.0, what);
    }
    {
        // One voice: a PAN SPREAD cloud on C4, then an Oscillator sine on C6 (full right at WIDTH
        // 100%) takes the voice. Once the cloud's last grains end, the sine is panned as any other
        // Oscillator note, and the routing comes back without a step.
        auto p = granular();
        setParameter (*p, "grPanSpread", 100.0f);
        setParameter (*p, "width", 1.0f);
        setParameter (*p, "voiceCount", 1.0f);
        setParameter (*p, "waveform", 0.0f);
        constexpr int stealAt = 94 * 256, total = 72000;
        const auto out = playIn (*p, 60, total, 256, [&p] (int start, juce::MidiBuffer& midi)
        {
            if (start == stealAt - 256)
                setParameter (*p, "source", 0.0f);
            if (start == stealAt)
                midi.addEvent (juce::MidiMessage::noteOn (1, 84, (juce::uint8) 100), 0);
        });
        double left = 0.0, right = 0.0;
        for (int i = total - 12000; i < total; ++i)
        {
            left  += (double) out.getSample (0, i) * out.getSample (0, i);
            right += (double) out.getSample (1, i) * out.getSample (1, i);
        }
        const double balance = 10.0 * std::log10 ((left + 1.0e-30) / right);
        std::snprintf (what, sizeof (what), "after the steal the sine on C6 is panned full right again (left %.1f dB under right)", -balance);
        check (balance < -60.0, what);

        // Sample-to-sample steps after the cloud has gone: none bigger than the sine's own at the end.
        const auto largestStep = [&out] (int c, int from, int to)
        {
            double largest = 0.0;
            for (int i = from + 1; i < to; ++i)
                largest = std::max (largest, (double) std::abs (out.getSample (c, i) - out.getSample (c, i - 1)));
            return largest;
        };
        const double sineStep = std::max (largestStep (0, total - 12000, total), largestStep (1, total - 12000, total));
        const double transition = std::max (largestStep (0, stealAt + 480, total - 12000), largestStep (1, stealAt + 480, total - 12000));
        std::snprintf (what, sizeof (what), "the routing comes back without a click (largest step %.5f, the sine's own %.5f)", transition, sineStep);
        check (transition <= sineStep * 1.05, what);
    }

    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
