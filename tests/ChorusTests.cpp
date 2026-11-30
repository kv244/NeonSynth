// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    The chorus of v1.15.0 (dsp/Chorus.h, on the summed voices in NeonSynthProcessor).

    The stage alone:
      - MIX 0: inactive (the processor skips it); MIX above 0: active; after MIX returns to 0
        it stays active until its fade has ended, then goes inactive;
      - at DEPTH 0 an impulse comes back once, 15 ms later, at its own height, on both sides;
      - starting (and starting again after it was skipped) the output is the dry signal exactly
        while the lines fill, and the copies never replay what played before the stage stopped;
      - level: at MIX 100% the RMS of sines to 5 kHz, a sawtooth chord and pink noise is within
        0.5 dB of the dry signal's, at the default sweep and at DEPTH 100% (RATE 1 and 5 Hz);
        a 10 kHz sine and white noise are printed, not gated (the Hermite tap's treble loss);
      - width: with a mono input (noise low-passed at 50 Hz), the correlation of left and right
        is 1 at DEPTH 0 and falls at every step as DEPTH rises (MIX 50% and 100%);
      - finite at 44.1, 48, 96 and 192 kHz with every knob at its extremes, and the delay is
        the same in milliseconds at each rate.
    Through the processor:
      - MIX 0 with RATE and DEPTH moved: bit-identical to a session that never touches them
        (that the defaults render as v1.14.0 did is tests/compare_versions.py's job);
      - click tests: turning MIX, DEPTH and RATE while a note sounds never steps the output more
        than 1.1 x the larger of the two steady settings' own largest step (RingFmTests' threshold);
      - 16 notes with the chorus at its extremes render finite audio at 44.1-192 kHz.

    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target ChorusTests
    Run the resulting ChorusTests executable; it exits non-zero on failure.
*/
#include "plugin/NeonSynthProcessor.h"
#include "dsp/Chorus.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <functional>
#include <memory>
#include <random>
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

    constexpr double twoPi = juce::MathConstants<double>::twoPi;
    double db (double level)   { return 20.0 * std::log10 (std::max (level, 1.0e-12)); }

    Chorus makeChorus (double rate, const ChorusSettings& s)
    {
        Chorus c;
        c.prepare (rate);
        c.setSettings (s);
        return c;
    }

    /** Runs `left` and `right` through the stage in 256-sample blocks, setSettings before each. */
    void run (Chorus& c, const ChorusSettings& s, std::vector<float>& left, std::vector<float>& right)
    {
        constexpr size_t block = 256;
        for (size_t start = 0; start < left.size(); start += block)
        {
            c.setSettings (s);
            const auto n = std::min (block, left.size() - start);
            if (c.isActive())
                c.process (left.data() + start, right.data() + start, (int) n);
        }
    }

    double rms (const std::vector<float>& x, size_t from)
    {
        double sum = 0.0;
        for (size_t i = from; i < x.size(); ++i)
            sum += (double) x[i] * (double) x[i];
        return std::sqrt (sum / (double) (x.size() - from));
    }

    double correlation (const std::vector<float>& a, const std::vector<float>& b, size_t from)
    {
        double ma = 0.0, mb = 0.0;
        const auto n = (double) (a.size() - from);
        for (size_t i = from; i < a.size(); ++i) { ma += a[i]; mb += b[i]; }
        ma /= n; mb /= n;
        double ab = 0.0, aa = 0.0, bb = 0.0;
        for (size_t i = from; i < a.size(); ++i)
        {
            const double x = a[i] - ma, y = b[i] - mb;
            ab += x * y; aa += x * x; bb += y * y;
        }
        return ab / std::sqrt (aa * bb);
    }

    /** A band-limited sawtooth chord (C3, E3, G3, harmonics up to 8 kHz), peak about 0.5. */
    std::vector<float> sawChord (double rate, size_t n)
    {
        std::vector<float> x (n, 0.0f);
        for (const double f0 : { 130.81, 164.81, 196.0 })
            for (int h = 1; f0 * h < 8000.0; ++h)
                for (size_t i = 0; i < n; ++i)
                    x[i] += (float) (0.12 / h * std::sin (twoPi * f0 * h * (double) i / rate));
        return x;
    }

    /** Uniform white noise, -0.5..0.5, always the same. */
    std::vector<float> whiteNoise (size_t n)
    {
        std::mt19937 random (7);
        std::uniform_real_distribution<float> uniform (-0.5f, 0.5f);
        std::vector<float> x (n);
        for (auto& v : x)
            v = uniform (random);
        return x;
    }

    /** Pink noise (-3 dB an octave, Paul Kellet's three-pole economy filter), from whiteNoise. */
    std::vector<float> pinkNoise (size_t n)
    {
        auto x = whiteNoise (n);
        float b0 = 0.0f, b1 = 0.0f, b2 = 0.0f;
        for (auto& v : x)
        {
            b0 = 0.99765f * b0 + v * 0.0990460f;
            b1 = 0.96300f * b1 + v * 0.2965164f;
            b2 = 0.57000f * b2 + v * 1.0526913f;
            v = 0.25f * (b0 + b1 + b2 + v * 0.1848f);
        }
        return x;
    }

    //==========================================================================
    void stageTests()
    {
        std::printf ("The stage alone\n");
        char what[256];
        constexpr double testRate = 48000.0;

        // Active and inactive.
        {
            Chorus c;
            c.prepare (testRate);
            check (! c.isActive(), "a fresh stage at MIX 0: inactive (the processor skips it)");
            ChorusSettings s;
            s.rateHz = 3.0f;
            s.depth = 1.0f;
            c.setSettings (s);
            check (! c.isActive(), "RATE and DEPTH alone do not switch it on");
            s.mix = 0.4f;
            c.setSettings (s);
            check (c.isActive(), "MIX 40%: active");
            s.mix = 7.0f;   // out of range: clamped to 100%
            c.setSettings (s);
            check (c.isActive(), "MIX out of range is clamped, still active");

            std::vector<float> l (4800, 0.25f), r (4800, 0.25f);   // 100 ms: the lines fill and MIX fades in
            run (c, s, l, r);
            s.mix = 0.0f;
            c.setSettings (s);
            check (c.isActive(), "MIX back to 0: still active while the fade to 0 runs");
            std::vector<float> l2 (256, 0.25f), r2 (256, 0.25f);
            c.process (l2.data(), r2.data(), 256);   // 5.3 ms of the 20 ms fade
            c.setSettings (s);
            check (c.isActive(), "... still active 5 ms into the fade");
            std::vector<float> l3 (1024, 0.25f), r3 (1024, 0.25f);
            c.process (l3.data(), r3.data(), 1024);   // the fade ends inside this block
            c.setSettings (s);
            check (! c.isActive() && l3.back() == 0.25f && r3.back() == 0.25f,
                   "once the fade has ended: inactive, and the block's last samples are the dry signal exactly");
        }

        // DEPTH 0: one copy, 15 ms late, at full height.
        {
            ChorusSettings s;
            s.depth = 0.0f;
            s.mix = 1.0f;
            auto c = makeChorus (testRate, s);
            std::vector<float> l ((size_t) (0.3 * testRate), 0.0f), r = l;
            const size_t at = (size_t) (0.2 * testRate);   // after the lines have filled and MIX has faded in
            l[at] = r[at] = 1.0f;
            run (c, s, l, r);
            const size_t expected = at + (size_t) std::lround (Chorus::centreDelaySeconds * testRate);
            float other = 0.0f;
            for (size_t i = 0; i < l.size(); ++i)
                if (i != expected)
                    other = std::max ({ other, std::abs (l[i]), std::abs (r[i]) });
            std::snprintf (what, sizeof (what), "DEPTH 0, MIX 100%%: an impulse comes back %.3f ms later at %.6f (left) and %.6f (right), nothing else (%.1e)",
                           1000.0 * (double) (expected - at) / testRate, (double) l[expected], (double) r[expected], (double) other);
            check (l[expected] == 1.0f && r[expected] == 1.0f && other == 0.0f, what);
        }

        // Starting: dry exactly while the lines fill; no replay of old sound after a stop.
        {
            ChorusSettings s;
            s.mix = 1.0f;
            auto c = makeChorus (testRate, s);
            const auto primed = (size_t) std::ceil (Chorus::primeSeconds * testRate);
            std::vector<float> l ((size_t) testRate / 10), r;
            for (size_t i = 0; i < l.size(); ++i)
                l[i] = (float) std::sin (twoPi * 300.0 * (double) i / testRate);
            r = l;
            const auto dry = l;
            run (c, s, l, r);
            bool dryWhileFilling = true;
            for (size_t i = 0; i < primed; ++i)
                dryWhileFilling = dryWhileFilling && l[i] == dry[i] && r[i] == dry[i];
            check (dryWhileFilling, "starting at MIX 100%: the first 25 ms are the dry signal exactly, while the lines fill");
            check (l.back() != dry.back(), "... then the copy fades in");

            // Loud sound, then MIX 0 until the stage is skipped, then MIX 100% on silence.
            s.mix = 0.0f;
            std::vector<float> fadeL ((size_t) testRate / 10, 0.9f), fadeR = fadeL;
            run (c, s, fadeL, fadeR);
            c.setSettings (s);
            check (! c.isActive(), "MIX 0 again: skipped once the fade has ended");
            s.mix = 1.0f;
            std::vector<float> quietL ((size_t) testRate / 5, 0.0f), quietR = quietL;
            run (c, s, quietL, quietR);
            const bool silent = std::all_of (quietL.begin(), quietL.end(), [] (float v) { return v == 0.0f; })
                             && std::all_of (quietR.begin(), quietR.end(), [] (float v) { return v == 0.0f; });
            check (silent, "MIX 100% again on silence: the copies never replay the sound from before the stop");

            // reset() (the processor's, e.g. on a transport jump) starts the filling again.
            c.reset();
            std::vector<float> afterL (512, 0.5f), afterR = afterL;
            run (c, s, afterL, afterR);
            check (std::all_of (afterL.begin(), afterL.end(), [] (float v) { return v == 0.5f; }), "after reset(): dry exactly while the lines fill again");
        }

        // Level at MIX 100%.
        {
            constexpr size_t n = (size_t) (4.5 * testRate);
            const size_t from = (size_t) (0.5 * testRate);   // after the lines have filled and MIX has faded in: 4 s measured
            struct Signal { const char* name; std::vector<float> x; bool gated; };
            std::vector<Signal> signals;
            for (const double hz : { 110.0, 1000.0, 5000.0, 10000.0 })
            {
                std::vector<float> x (n);
                for (size_t i = 0; i < n; ++i)
                    x[i] = 0.5f * (float) std::sin (twoPi * hz * (double) i / testRate);
                signals.push_back ({ hz == 110.0 ? "110 Hz" : hz == 1000.0 ? "1 kHz" : hz == 5000.0 ? "5 kHz" : "10 kHz*", x, hz < 6000.0 });
            }
            signals.push_back ({ "saw chord", sawChord (testRate, n), true });
            signals.push_back ({ "pink noise", pinkNoise (n), true });
            signals.push_back ({ "white noise*", whiteNoise (n), false });

            double worst = 0.0;
            for (const auto& sweep : { ChorusSettings { 0.6f, 0.5f, 1.0f }, ChorusSettings { 5.0f, 1.0f, 1.0f }, ChorusSettings { 1.0f, 1.0f, 1.0f } })
            {
                std::printf ("    RATE %.1f Hz, DEPTH %.0f%%:", (double) sweep.rateHz, 100.0 * sweep.depth);
                for (const auto& sig : signals)
                {
                    auto c = makeChorus (testRate, sweep);
                    auto l = sig.x, r = sig.x;
                    run (c, sweep, l, r);
                    const double dryRms = rms (sig.x, from);
                    const double diff = std::max (std::abs (db (rms (l, from) / dryRms)), std::abs (db (rms (r, from) / dryRms)));
                    if (sig.gated)
                        worst = std::max (worst, diff);
                    std::printf ("  %s %+.3f dB", sig.name, db (rms (l, from) / dryRms));
                }
                std::printf ("\n");
            }
            std::printf ("    (* not gated: the Hermite tap's treble loss, averaged over the moving fractional position,\n"
                         "       is 0.3 dB at 10 kHz and grows towards Nyquist; full-band white noise, half its power above 12 kHz, loses 0.9 dB)\n");
            std::snprintf (what, sizeof (what), "MIX 100%%: the sines to 5 kHz, the saw chord and pink noise within %.3f dB of the dry level (limit 0.5)", worst);
            check (worst < 0.5, what);
        }

        // Width: the sides' correlation falls as DEPTH rises. Measured on noise low-passed at 50 Hz,
        // whose autocorrelation falls steadily with the lag (exp (-2 pi 50 Hz x lag)), so the
        // correlation falls steadily as the two copies' delays move further apart. (On a chord of
        // harmonics the correlation is a sum of Bessel J0 terms: it falls to about 0 by DEPTH 25%
        // and then wanders around it; the chord's figures are printed for information.)
        {
            constexpr size_t n = (size_t) (8.5 * testRate);
            const size_t from = (size_t) (0.5 * testRate);   // then 8 s: 8 whole periods at 1 Hz
            std::vector<float> slow = whiteNoise (n);
            {
                const float a = (float) (1.0 - std::exp (-twoPi * 50.0 / testRate));
                float y = 0.0f;
                for (auto& v : slow)
                    v = (y += a * (v - y)) * 4.0f;
            }
            const auto chord = sawChord (testRate, n);
            for (const float mix : { 0.5f, 1.0f })
            {
                std::vector<double> values;
                std::printf ("    MIX %.0f%%, RATE 1 Hz, correlation of left and right (saw chord in brackets):", 100.0 * mix);
                for (const float d : { 0.0f, 0.1f, 0.25f, 0.5f, 1.0f })
                {
                    const ChorusSettings s { 1.0f, d, mix };
                    auto c = makeChorus (testRate, s);
                    auto l = slow, r = slow;
                    run (c, s, l, r);
                    values.push_back (correlation (l, r, from));
                    auto c2 = makeChorus (testRate, s);
                    auto l2 = chord, r2 = chord;
                    run (c2, s, l2, r2);
                    std::printf ("  %.0f%% %.4f (%.3f)", 100.0 * d, values.back(), correlation (l2, r2, from));
                }
                std::printf ("\n");
                bool falling = values[0] > 0.999999;
                for (size_t i = 1; i < values.size(); ++i)
                    falling = falling && values[i] < values[i - 1];
                std::snprintf (what, sizeof (what), "MIX %.0f%%: correlation 1 at DEPTH 0 (%.6f), falling at every step as DEPTH rises, to %.4f at 100%%",
                               100.0 * mix, values[0], values.back());
                check (falling, what);
            }
        }

        // Every testRate: finite at the extremes, and the same delay in milliseconds.
        for (const double r : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            bool finite = true;
            float peak = 0.0f;
            for (const auto& s : { ChorusSettings { Chorus::maxRateHz, 1.0f, 1.0f }, ChorusSettings { Chorus::minRateHz, 1.0f, 1.0f },
                                   ChorusSettings { Chorus::maxRateHz, 1.0f, 0.5f }, ChorusSettings { -3.0f, 4.0f, 1.0f } })   // the last out of range
            {
                auto c = makeChorus (r, s);
                std::vector<float> l = sawChord (r, (size_t) (2.0 * r)), rr = l;
                run (c, s, l, rr);
                for (size_t i = 0; i < l.size(); ++i)
                {
                    finite = finite && std::isfinite (l[i]) && std::isfinite (rr[i]);
                    peak = std::max ({ peak, std::abs (l[i]), std::abs (rr[i]) });
                }
            }

            const ChorusSettings still { 1.0f, 0.0f, 1.0f };
            auto c = makeChorus (r, still);
            std::vector<float> l ((size_t) (0.3 * r), 0.0f), rr = l;
            const size_t at = (size_t) (0.2 * r);
            l[at] = 1.0f;
            run (c, still, l, rr);
            size_t loudest = 0;
            for (size_t i = 0; i < l.size(); ++i)
                if (std::abs (l[i]) > std::abs (l[loudest]))
                    loudest = i;
            const double delayMs = 1000.0 * (double) (loudest - at) / r;
            std::snprintf (what, sizeof (what), "%.1f kHz: finite at every extreme (peak %.3f), DEPTH 0's delay %.3f ms (15 within a sample)",
                           r / 1000.0, (double) peak, delayMs);
            check (finite && peak < 1.0f && std::abs (delayMs - 15.0) <= 1000.0 / r, what);
        }
    }

    //==========================================================================
    // Through the processor.

    double rate = 48000.0;   // the processor renders' rate (the finite test changes it)

    void setParameter (juce::AudioProcessor& p, const juce::String& id, float value)
    {
        for (auto* param : p.getParameters())
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param); ranged != nullptr && ranged->getParameterID() == id)
                ranged->setValueNotifyingHost (ranged->convertTo0to1 (value));
    }

    struct Event
    {
        juce::int64 sample;
        juce::MidiMessage message;
        juce::String parameter {};
        float value = 0.0f;
    };

    Event noteOn (double seconds, int note, int velocity = 100) { return { (juce::int64) (seconds * rate), juce::MidiMessage::noteOn (1, note, (juce::uint8) velocity), {}, 0.0f }; }
    Event change (double seconds, const juce::String& id, float value)
    {
        return { (juce::int64) (seconds * rate), juce::MidiMessage(), id, value };
    }

    /** The left channel of `seconds` through a fresh processor (on the heap: it is large): sine,
        filter off, width 0, sustain 1, one voice, then `configure`, then the events. */
    std::vector<float> render (const std::function<void (NeonSynthProcessor&)>& configure, const std::vector<Event>& events,
                               double seconds, int blockSize = 256)
    {
        auto p = std::make_unique<NeonSynthProcessor>();
        setParameter (*p, "waveform", 0.0f);
        setParameter (*p, "filterEnabled", 0.0f);
        setParameter (*p, "width", 0.0f);
        setParameter (*p, "sustain", 1.0f);
        setParameter (*p, "release", 0.05f);
        configure (*p);
        p->setRateAndBufferSizeDetails (rate, blockSize);
        p->prepareToPlay (rate, blockSize);

        std::vector<float> audio;
        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi;
        const auto total = (juce::int64) (seconds * rate);
        for (juce::int64 start = 0; start < total; start += blockSize)
        {
            midi.clear();
            for (const auto& e : events)
            {
                if (e.parameter.isNotEmpty())
                {
                    if (e.sample > start - blockSize && e.sample <= start)
                        setParameter (*p, e.parameter, e.value);
                }
                else if (e.sample >= start && e.sample < start + blockSize)
                {
                    midi.addEvent (e.message, (int) (e.sample - start));
                }
            }
            p->processBlock (buffer, midi);
            audio.insert (audio.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + blockSize);
            audio.insert (audio.end(), buffer.getReadPointer (1), buffer.getReadPointer (1) + blockSize);   // left block, then right block
        }
        p->releaseResources();
        return audio;
    }

    /** One side of a render (`render` interleaves left and right blocks of `blockSize`). */
    std::vector<float> side (const std::vector<float>& both, int channel, int blockSize = 256)
    {
        std::vector<float> out;
        for (size_t start = (size_t) channel * (size_t) blockSize; start < both.size(); start += 2 * (size_t) blockSize)
            out.insert (out.end(), both.begin() + (std::ptrdiff_t) start, both.begin() + (std::ptrdiff_t) (start + (size_t) blockSize));
        return out;
    }

    bool identical (const std::vector<float>& a, const std::vector<float>& b)
    {
        return a.size() == b.size() && std::memcmp (a.data(), b.data(), a.size() * sizeof (float)) == 0;
    }

    float largestStep (const std::vector<float>& x, double fromSeconds, double toSeconds)
    {
        float most = 0.0f;
        for (auto i = (size_t) (fromSeconds * rate) + 1; i < std::min (x.size(), (size_t) (toSeconds * rate)); ++i)
            most = std::max (most, std::abs (x[i] - x[i - 1]));
        return most;
    }

    /** The larger of the two sides' largest steps. */
    float largestStepBoth (const std::vector<float>& both, double fromSeconds, double toSeconds)
    {
        return std::max (largestStep (side (both, 0), fromSeconds, toSeconds), largestStep (side (both, 1), fromSeconds, toSeconds));
    }

    void processorTests()
    {
        std::printf ("\nThrough the processor\n");
        char what[256];

        // MIX 0, RATE and DEPTH moved: v1.14's output, bit for bit.
        {
            const std::vector<Event> notes { noteOn (0.0, 60), noteOn (0.05, 64), noteOn (0.1, 67) };
            const auto untouched = render ([] (NeonSynthProcessor& p) { setParameter (p, "voiceCount", 8.0f); setParameter (p, "width", 100.0f); }, notes, 0.5);
            const auto moved = render ([] (NeonSynthProcessor& p)
                                       {
                                           setParameter (p, "voiceCount", 8.0f);
                                           setParameter (p, "width", 100.0f);
                                           setParameter (p, "chorusRate", 4.5f);
                                           setParameter (p, "chorusDepth", 100.0f);
                                       }, notes, 0.5);
            check (identical (untouched, moved), "MIX 0 with RATE 4.5 Hz and DEPTH 100%: bit-identical to the untouched session (both sides)");
            const auto on = render ([] (NeonSynthProcessor& p)
                                    {
                                        setParameter (p, "voiceCount", 8.0f);
                                        setParameter (p, "width", 100.0f);
                                        setParameter (p, "chorusMix", 50.0f);
                                    }, notes, 0.5);
            check (! identical (untouched, on), "MIX 50%: the chorus changes the sound");
        }

        // Click tests: one sine voice (A4), MIX, DEPTH and RATE turned while it sounds.
        struct Case { const char* id; float low, high; };
        for (const auto& c : { Case { "chorusMix", 0.0f, 100.0f }, Case { "chorusDepth", 0.0f, 100.0f }, Case { "chorusRate", Chorus::minRateHz, Chorus::maxRateHz } })
        {
            const char* const id = c.id;
            const auto settle = [id] (float value)
            {
                return [id, value] (NeonSynthProcessor& p)
                {
                    setParameter (p, "voiceCount", 1.0f);
                    setParameter (p, "chorusMix", 100.0f);   // for DEPTH and RATE; MIX's case sets its own
                    setParameter (p, id, value);
                };
            };
            const float steadyLow  = largestStepBoth (render (settle (c.low),  { noteOn (0.0, 69, 127) }, 0.6), 0.15, 0.6);
            const float steadyHigh = largestStepBoth (render (settle (c.high), { noteOn (0.0, 69, 127) }, 0.6), 0.15, 0.6);
            const float limit = 1.1f * std::max (steadyLow, steadyHigh);
            const auto turned = render (settle (c.low),
                                        { noteOn (0.0, 69, 127), change (0.15, c.id, c.high), change (0.3, c.id, c.low),
                                          change (0.45, c.id, 0.6f * c.high), change (0.5, c.id, c.high), change (0.6, c.id, c.low) }, 0.8, 64);
            const float step = std::max (largestStep (side (turned, 0, 64), 0.1, 0.8), largestStep (side (turned, 1, 64), 0.1, 0.8));
            std::snprintf (what, sizeof (what), "%s turned while a note sounds: largest step %.4f (steady: %.4f and %.4f)",
                           c.id, (double) step, (double) steadyLow, (double) steadyHigh);
            check (step <= limit, what);
        }

        // 16 notes, the chorus at its extremes, at every rate.
        for (const double r : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            rate = r;
            const auto chord = render ([] (NeonSynthProcessor& p)
                                       {
                                           setParameter (p, "waveform", 3.0f);   // sawtooth
                                           setParameter (p, "voiceCount", 16.0f);
                                           setParameter (p, "width", 100.0f);
                                           setParameter (p, "chorusMix", 100.0f);
                                           setParameter (p, "chorusDepth", 100.0f);
                                           setParameter (p, "chorusRate", Chorus::maxRateHz);
                                       },
                                       { noteOn (0.0, 48, 127), noteOn (0.0, 52, 127), noteOn (0.0, 55, 127), noteOn (0.0, 59, 127),
                                         noteOn (0.0, 60, 127), noteOn (0.0, 64, 127), noteOn (0.0, 67, 127), noteOn (0.0, 71, 127),
                                         noteOn (0.0, 72, 127), noteOn (0.0, 76, 127), noteOn (0.0, 79, 127), noteOn (0.0, 83, 127),
                                         noteOn (0.0, 84, 127), noteOn (0.0, 88, 127), noteOn (0.0, 91, 127), noteOn (0.0, 95, 127) }, 1.0);
            const bool finite = std::all_of (chord.begin(), chord.end(), [] (float v) { return std::isfinite (v); });
            const float peak = std::abs (*std::max_element (chord.begin(), chord.end(), [] (float a, float b) { return std::abs (a) < std::abs (b); }));
            std::snprintf (what, sizeof (what), "%.1f kHz: 16 sawtooth notes, MIX and DEPTH 100%%, RATE 5 Hz: finite (peak %.3f)", r / 1000.0, (double) peak);
            check (finite && peak > 0.01f, what);
        }
        rate = 48000.0;
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;   // the processor's message-thread parts

    stageTests();
    processorTests();

    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "SOME TESTS FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
