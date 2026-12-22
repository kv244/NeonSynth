// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    The echo of v1.15.0 (dsp/Echo.h), alone and through the processor.

    The stage alone:
      - MIX 0: inactive; turned to 0 it stays active until its fade has ended, and the old
        repeats do not come back when MIX rises again; not prepared, process() does nothing;
      - timing: an impulse's first four repeats, each timed by its first moment (the TONE
        low-pass spreads a repeat but, compensated, does not move its centre), within 1 sample
        of k x the time asked, at 44.1, 48, 96 and 192 kHz: SYNC on for every division at 60,
        97, 120 and 180 BPM, and SYNC off at 1, 37.3, 350 and 2000 ms;
      - PING-PONG: a mono impulse's repeats alternate L, R, L, R..., the other side silent;
        off, each side echoes only itself;
      - decay: at FEEDBACK 95% and TONE 20 kHz, from full-scale and +12 dB bursts (a sine and
        noise), each repeat's peak is lower than the one before and no repeat passes the
        clipper's ceiling;
      - tail: the repeats fall under -120 dBFS within tailSeconds(), measured at FEEDBACK 95%,
        TONE 20 kHz; maxTailSeconds is tailSeconds() of the longest echo and no less than any;
      - clicks: through a TIME sweep, a jump of TIME and tempo changes, the output never steps
        more than 1.1 x the larger steady setting's largest step x (1 + maxGlideRate), the
        bend's own allowance (the read point moves at up to twice its speed); a hard switch
        between the same two settings is printed against it, to show what a click would be;
      - reset() silences the lines; finite and bounded at the extremes at 192 kHz.
    Through the processor:
      - getTailLengthSeconds() covers the measured tail of a full-velocity note; reset() leaves
        the echo silent.

    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target EchoTests
    Run the resulting EchoTests executable; it exits non-zero on failure.
*/
#include "plugin/NeonSynthProcessor.h"
#include "dsp/Echo.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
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
    constexpr int blockSize = 64;
    double db (double level)   { return 20.0 * std::log10 (std::max (level, 1.0e-12)); }

    struct Stereo
    {
        std::vector<float> left, right;
    };

    /** The input through a prepared echo, in blocks; `perBlock` may change the settings before each block. */
    Stereo run (Echo& echo, const Stereo& input,
                const std::function<void (Echo&, size_t blockStart)>& perBlock = {})
    {
        Stereo out = input;
        for (size_t start = 0; start < out.left.size(); start += blockSize)
        {
            if (perBlock)
                perBlock (echo, start);
            const int n = (int) std::min ((size_t) blockSize, out.left.size() - start);
            if (echo.isActive())
                echo.process (out.left.data() + start, out.right.data() + start, n);
        }
        return out;
    }

    Stereo silence (size_t samples)   { return { std::vector<float> (samples, 0.0f), std::vector<float> (samples, 0.0f) }; }

    EchoSettings settingsWith (bool sync, int division, float timeMs, float feedback, float toneHz, bool pingPong, float mix)
    {
        return { sync, division, timeMs, feedback, toneHz, pingPong, mix };
    }

    /** First moment and sum of x over [from, to). */
    void moment (const std::vector<float>& x, double from, double to, double& centre, double& area)
    {
        double sum = 0.0, weighted = 0.0;
        for (auto i = (size_t) std::max (0.0, std::ceil (from)); i < std::min (x.size(), (size_t) to); ++i)
        {
            sum += x[i];
            weighted += (double) i * x[i];
        }
        area = sum;
        centre = sum != 0.0 ? weighted / sum : -1.0;
    }

    double energy (const std::vector<float>& x, double from, double to)
    {
        double e = 0.0;
        for (auto i = (size_t) std::max (0.0, std::ceil (from)); i < std::min (x.size(), (size_t) to); ++i)
            e += (double) x[i] * x[i];
        return e;
    }

    float largestStep (const std::vector<float>& x, size_t from, size_t to)
    {
        float most = 0.0f;
        for (size_t i = std::max<size_t> (from, 1); i < std::min (x.size(), to); ++i)
            most = std::max (most, std::abs (x[i] - x[i - 1]));
        return most;
    }

    //==========================================================================
    /** v1.18.3: MIX from 0 again starts with an empty line without clearing it: nothing old is heard at any
        TIME, and what follows is a new echo's sound, sample for sample. */
    void restartTests()
    {
        std::printf ("\nMIX to 0 and back\n");
        for (const double rate : { 44100.0, 192000.0 })
            for (const float timeMs : { 1.0f, 333.3f, 2000.0f })
                for (const bool pingPong : { false, true })
                {
                    auto s = settingsWith (false, 0, timeMs, 0.8f, 9000.0f, pingPong, 1.0f);
                    Echo used, unused;
                    used.prepare (rate);
                    unused.prepare (rate);
                    auto tone = silence ((size_t) (3.5 * rate));   // longer than the line: all of it is written
                    for (size_t i = 0; i < tone.left.size(); ++i)
                        tone.left[i] = tone.right[i] = 0.4f * (float) std::sin (twoPi * 330.0 * (double) i / rate);
                    used.setSettings (s, 120.0);
                    run (used, tone);
                    s.mix = 0.0f;
                    used.setSettings (s, 120.0);
                    run (used, silence ((size_t) (0.1 * rate)));
                    const bool skipped = ! used.isActive();

                    s.mix = 1.0f;
                    used.setSettings (s, 120.0);
                    unused.setSettings (s, 120.0);
                    auto input = silence ((size_t) (5.0 * rate));
                    for (size_t i = 0; i < (size_t) (0.05 * rate); ++i)   // a short burst, then the repeats
                        input.left[(size_t) rate + i] = 0.4f * (float) std::sin (twoPi * 500.0 * (double) i / rate);
                    const auto a = run (used, input), b = run (unused, input);
                    char text[200];
                    std::snprintf (text, sizeof (text), "%.1f kHz, TIME %.1f ms%s: the old repeats stay away and the new ones are a fresh echo's, bit for bit",
                                   rate / 1000.0, (double) timeMs, pingPong ? ", PING-PONG" : "");
                    check (skipped && a.left == b.left && a.right == b.right, text);
                }
    }

    //==========================================================================
    void activityTests()
    {
        std::printf ("Activity\n");
        constexpr double rate = 48000.0;
        Echo echo;
        {
            Echo unprepared;
            float l = 0.5f, r = 0.25f;
            unprepared.setSettings (settingsWith (false, 4, 10.0f, 0.5f, 6000.0f, false, 1.0f), 120.0);
            unprepared.process (&l, &r, 1);
            check (l == 0.5f && r == 0.25f, "not prepared: process() leaves the audio as it is");
        }
        echo.prepare (rate);
        echo.setSettings (EchoSettings {}, 120.0);
        check (! echo.isActive(), "MIX 0 (the default): inactive, the stage is skipped");

        auto s = settingsWith (false, 4, 100.0f, 0.9f, 6000.0f, false, 1.0f);
        echo.setSettings (s, 120.0);
        check (echo.isActive(), "MIX above 0: active");

        Stereo tone = silence ((size_t) (0.5 * rate));
        for (size_t i = 0; i < tone.left.size(); ++i)
            tone.left[i] = tone.right[i] = 0.25f * (float) std::sin (twoPi * 220.0 * (double) i / rate);
        run (echo, tone);
        s.mix = 0.0f;
        echo.setSettings (s, 120.0);
        check (echo.isActive(), "MIX turned to 0: still active while the wet signal fades");
        auto fade = silence ((size_t) (Echo::smoothingSeconds * rate) + blockSize);
        Stereo faded = fade;
        echo.process (faded.left.data(), faded.right.data(), (int) fade.left.size());
        check (! echo.isActive(), "once the fade has ended: inactive");

        s.mix = 1.0f;
        echo.setSettings (s, 120.0);
        const auto after = run (echo, silence ((size_t) (0.5 * rate)));
        const double e = energy (after.left, 0, (double) after.left.size()) + energy (after.right, 0, (double) after.right.size());
        check (e == 0.0, "MIX back above 0: the old repeats do not come back (the lines were cleared)");

        // The divisions held to the list, the tempo to minBpm..maxBpm.
        check (Echo::delaySeconds (settingsWith (true, 99, 0.0f, 0.0f, 0.0f, false, 1.0f), 120.0) == 0.125
               && Echo::delaySeconds (settingsWith (true, -3, 0.0f, 0.0f, 0.0f, false, 1.0f), 10.0) == Echo::maxDelaySeconds,
               "a division out of the list and a tempo under 40 BPM are held to the range (3 s at most)");
    }

    //==========================================================================
    void timingTests()
    {
        std::printf ("\nTiming (first moments of the first four repeats)\n");
        constexpr int repeats = 4;
        char what[256];
        for (const double rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
        {
            const auto measure = [rate] (const EchoSettings& s, double bpm) -> double
            {
                Echo echo;
                echo.prepare (rate);
                echo.setSettings (s, bpm);
                const double d = Echo::delaySeconds (s, bpm) * rate;
                auto input = silence ((size_t) ((repeats + 0.5) * d) + 8);
                input.left[0] = input.right[0] = 0.25f;   // under the clipper's knee: the loop is linear
                const auto out = run (echo, input);
                double worst = 0.0;
                for (int k = 1; k <= repeats; ++k)
                {
                    double centre = 0.0, area = 0.0;
                    moment (out.left, (k - 0.5) * d, (k + 0.5) * d, centre, area);
                    worst = std::max (worst, area > 0.0 ? std::abs (centre - k * d) : 1.0e9);
                }
                return worst;
            };

            double worstSync = 0.0, worstFree = 0.0;
            for (const double bpm : { 60.0, 97.0, 120.0, 180.0 })
                for (int division = 0; division < (int) Echo::divisionBeats.size(); ++division)
                    for (const float tone : { 6000.0f, 20000.0f })
                        worstSync = std::max (worstSync, measure (settingsWith (true, division, 350.0f, 0.5f, tone, false, 1.0f), bpm));
            for (const float ms : { 1.0f, 37.3f, 350.0f, 2000.0f })
                worstFree = std::max (worstFree, measure (settingsWith (false, 0, ms, 0.5f, ms < 2.0f ? 20000.0f : 6000.0f, false, 1.0f), 120.0));

            std::snprintf (what, sizeof (what), "%.1f kHz: SYNC on, every division at 60-180 BPM: worst error %.5f samples", rate / 1000.0, worstSync);
            check (worstSync <= 1.0, what);
            std::snprintf (what, sizeof (what), "%.1f kHz: SYNC off, 1-2000 ms: worst error %.5f samples", rate / 1000.0, worstFree);
            check (worstFree <= 1.0, what);
        }
    }

    //==========================================================================
    void pingPongTests()
    {
        std::printf ("\nPing-pong\n");
        constexpr double rate = 48000.0;
        char what[256];
        for (const bool pingPong : { true, false })
        {
            Echo echo;
            echo.prepare (rate);
            const auto s = settingsWith (false, 0, 100.0f, 0.7f, 20000.0f, pingPong, 1.0f);
            echo.setSettings (s, 120.0);
            const double d = 0.1 * rate;
            auto input = silence ((size_t) (6.5 * d));
            input.left[0] = input.right[0] = 0.25f;
            const auto out = run (echo, input);
            double worstLeak = 0.0;
            bool sides = true;
            for (int k = 1; k <= 6; ++k)
            {
                const double l = energy (out.left, (k - 0.5) * d, (k + 0.5) * d), r = energy (out.right, (k - 0.5) * d, (k + 0.5) * d);
                if (pingPong)
                {
                    const bool onLeft = k % 2 == 1;
                    sides = sides && (onLeft ? l > 0.0 : r > 0.0);
                    worstLeak = std::max (worstLeak, onLeft ? r / l : l / r);
                }
                else
                {
                    sides = sides && l > 0.0 && std::abs (l - r) <= 1.0e-9 * l;
                }
            }
            if (pingPong)
            {
                std::snprintf (what, sizeof (what), "PING-PONG on: a mono impulse's repeats go L, R, L, R, L, R (the other side %.0f dB down)", 10.0 * std::log10 (std::max (worstLeak, 1.0e-30)));
                check (sides && worstLeak < 1.0e-6, what);
            }
            else
            {
                check (sides, "PING-PONG off: every repeat on both sides, each side echoing itself");
            }
        }

        // Stereo input, ping-pong: a left-only impulse still starts on the left, at half level (the mean of the sides).
        Echo echo;
        echo.prepare (rate);
        echo.setSettings (settingsWith (false, 0, 100.0f, 0.5f, 20000.0f, true, 1.0f), 120.0);
        auto input = silence ((size_t) (2.5 * 0.1 * rate));
        input.left[0] = 0.5f;
        const auto out = run (echo, input);
        double centre = 0.0, area = 0.0;
        moment (out.left, 0.5 * 0.1 * rate, 1.5 * 0.1 * rate, centre, area);
        std::snprintf (what, sizeof (what), "a left-only impulse in ping-pong: its first repeat on the left at the sides' mean (%.4f of 0.25)", area);
        check (std::abs (area - 0.25) < 1.0e-4, what);
    }

    //==========================================================================
    void decayTests()
    {
        std::printf ("\nDecay at FEEDBACK 95%%, TONE 20 kHz\n");
        constexpr double rate = 48000.0;
        char what[256];
        struct Burst { const char* name; float level; bool noise; };
        for (const auto& burst : { Burst { "full-scale sine", 1.0f, false }, Burst { "+12 dB sine", 4.0f, false },
                                   Burst { "full-scale noise", 1.0f, true }, Burst { "+12 dB noise", 4.0f, true } })
            for (const bool pingPong : { false, true })
            {
                Echo echo;
                echo.prepare (rate);
                echo.setSettings (settingsWith (false, 0, 200.0f, Echo::maxFeedback, Echo::maxToneHz, pingPong, 1.0f), 120.0);
                const double d = 0.2 * rate;
                constexpr int count = 40;
                auto input = silence ((size_t) ((count + 0.5) * d));
                std::mt19937 random (7);
                std::uniform_real_distribution<float> uniform (-1.0f, 1.0f);
                for (size_t i = 0; i < (size_t) (0.05 * rate); ++i)
                    input.left[i] = input.right[i] = burst.level * (burst.noise ? uniform (random) : (float) std::sin (twoPi * 200.0 * (double) i / rate));
                const auto out = run (echo, input);

                float ceilingSeen = 0.0f;
                bool falling = true;
                float previous = 1.0e9f;
                for (int k = 1; k <= count; ++k)
                {
                    float peak = 0.0f;
                    for (auto i = (size_t) ((k - 0.5) * d); i < (size_t) ((k + 0.5) * d); ++i)
                    {
                        // The wet signal: the output less the dry input (MIX 100%).
                        const float wet = std::max (std::abs (out.left[i] - input.left[i]), std::abs (out.right[i] - input.right[i]));
                        peak = std::max (peak, wet);
                    }
                    falling = falling && peak < previous;
                    previous = peak;
                    ceilingSeen = std::max (ceilingSeen, peak);
                }
                std::snprintf (what, sizeof (what), "%s%s: 40 repeats, each lower than the last; the highest %.4f (ceiling %.1f), the 40th at %.1f dB",
                               burst.name, pingPong ? ", ping-pong" : "", ceilingSeen, Echo::clipCeiling, db (previous));
                check (falling && ceilingSeen <= Echo::clipCeiling, what);
            }
    }

    //==========================================================================
    void tailTests()
    {
        std::printf ("\nTail\n");
        char what[256];
        struct Case { double rate; EchoSettings s; double bpm; };
        for (const auto& c : { Case { 48000.0,  settingsWith (false, 0, 50.0f, 0.95f, 20000.0f, false, 1.0f), 120.0 },
                               Case { 48000.0,  settingsWith (false, 0, 50.0f, 0.95f, 20000.0f, true, 1.0f), 120.0 },
                               Case { 192000.0, settingsWith (false, 0, 20.0f, 0.95f, 20000.0f, false, 1.0f), 120.0 },
                               Case { 44100.0,  settingsWith (true, 8, 0.0f, 0.95f, 20000.0f, true, 1.0f), 180.0 },
                               Case { 48000.0,  settingsWith (false, 0, 350.0f, 0.35f, 6000.0f, false, 1.0f), 120.0 } })
        {
            Echo echo;
            echo.prepare (c.rate);
            echo.setSettings (c.s, c.bpm);
            const double bound = Echo::tailSeconds (c.s);
            const double burstSeconds = 0.1;
            auto input = silence ((size_t) ((burstSeconds + bound * 1.2) * c.rate));
            for (size_t i = 0; i < (size_t) (burstSeconds * c.rate); ++i)
                input.left[i] = input.right[i] = (float) std::sin (twoPi * 100.0 * (double) i / c.rate);   // full scale, low: the slowest to fade
            const auto out = run (echo, input);
            size_t last = 0;
            for (size_t i = 0; i < out.left.size(); ++i)
                if (std::abs (out.left[i]) > Echo::silenceLevel || std::abs (out.right[i]) > Echo::silenceLevel)
                    last = i;
            const double measured = (double) last / c.rate - burstSeconds;
            std::snprintf (what, sizeof (what), "%.1f kHz, %s, FEEDBACK %.0f%%, TONE %.0f Hz%s: under -120 dBFS %.2f s after the input, tailSeconds() %.2f s",
                           c.rate / 1000.0, c.s.sync ? "1/16 at 180 BPM" : (c.s.timeMs < 30.0f ? "20 ms" : c.s.timeMs < 100.0f ? "50 ms" : "350 ms"),
                           c.s.feedback * 100.0f, c.s.toneHz, c.s.pingPong ? ", ping-pong" : "", measured, bound);
            check (measured > 0.0 && measured <= bound, what);
        }

        const double longest = Echo::tailSeconds (settingsWith (true, 0, 0.0f, Echo::maxFeedback, 20000.0f, true, 1.0f));
        double most = 0.0;
        for (int division = 0; division < (int) Echo::divisionBeats.size(); ++division)
            for (const float fb : { 0.0f, 0.35f, 0.9f, 0.95f })
            {
                most = std::max (most, Echo::tailSeconds (settingsWith (true, division, 0.0f, fb, 6000.0f, true, 1.0f)));
                most = std::max (most, Echo::tailSeconds (settingsWith (false, 0, Echo::maxTimeMs * (float) (division + 1) / 9.0f, fb, 6000.0f, true, 1.0f)));
            }
        std::snprintf (what, sizeof (what), "maxTailSeconds (%.0f s) is the longest echo's tailSeconds() (%.1f s) and no less than any other (%.1f s)",
                       Echo::maxTailSeconds, longest, most);
        check (std::abs (longest - Echo::maxTailSeconds) < 1.0e-9 && most <= Echo::maxTailSeconds, what);
        std::snprintf (what, sizeof (what), "FEEDBACK 0: one repeat and the margin (%.3f s at 350 ms)",
                       Echo::tailSeconds (settingsWith (false, 0, 350.0f, 0.0f, 6000.0f, false, 1.0f)));
        check (std::abs (Echo::tailSeconds (settingsWith (false, 0, 350.0f, 0.0f, 6000.0f, false, 1.0f)) - 0.35 * (1 + Echo::tailMarginRepeats)) < 1.0e-9, what);
        std::printf ("    (the -120 dBFS tail is under 10 s at FEEDBACK 95%% only for echoes up to %.1f ms)\n",
                     1000.0 * 10.0 / (Echo::tailSeconds (settingsWith (false, 0, 1000.0f, 0.95f, 6000.0f, false, 1.0f))));

        // v1.16.1: the tail ends on silence. What the loop holds sets it, so a quiet or finished echo
        // reports less than the bound, and nothing processed yet reports the bound.
        std::printf ("\nTail ends on silence\n");
        {
            const auto s = settingsWith (false, 0, 3000.0f, 0.95f, 20000.0f, true, 1.0f);   // 3 s, FEEDBACK 95%: the longest tail
            const double bound = Echo::tailSeconds (s);
            Echo echo;
            echo.prepare (48000.0);
            echo.setSettings (s, 120.0);
            check (std::abs (Echo::tailSeconds (s, -1.0f) - bound) < 1.0e-9 && echo.getEnvelopeLevel() < 0.0f,
                   "before any audio, the tail is the bound (the envelope is unknown)");

            auto quiet = silence (48000);
            run (echo, quiet);
            check (echo.getEnvelopeLevel() == 0.0f && Echo::tailSeconds (s, echo.getEnvelopeLevel()) == 0.0,
                   "an echo that has heard nothing reports no tail");

            // A short full-scale burst: the envelope is the level of its repeats, and the tail it gives is
            // the repeats above -120 dBFS from there, so it is at most the bound and shorter than the
            // bound once the repeats have fallen.
            auto burst = silence ((size_t) (0.1 * 48000.0));
            for (size_t i = 0; i < burst.left.size(); ++i)
                burst.left[i] = burst.right[i] = (float) std::sin (twoPi * 100.0 * (double) i / 48000.0);
            run (echo, burst);
            const float fresh = echo.getEnvelopeLevel();
            check (fresh > Echo::silenceLevel && Echo::tailSeconds (s, fresh) <= bound + 1.0e-9,
                   "after a burst, the tail is at most the bound");

            auto long_silence = silence ((size_t) (400.0 * 48000.0));   // 400 s: the repeats fall far under -120 dBFS
            run (echo, long_silence);
            check (echo.getEnvelopeLevel() < fresh * 0.5f && Echo::tailSeconds (s, echo.getEnvelopeLevel()) < bound,
                   "as the repeats die away, the tail shrinks (it ends on silence)");

            echo.reset();
            check (echo.getEnvelopeLevel() < 0.0f && std::abs (Echo::tailSeconds (s, echo.getEnvelopeLevel()) - bound) < 1.0e-9,
                   "reset() goes back to the bound until audio is processed again");
        }

        // v1.18.3: the repeats still in the line count, whatever FEEDBACK is. At 0 the envelope fell to
        // the input at once, so the host was told of no tail while the one repeat was still to come.
        for (const float feedback : { 0.0f, 0.001f, 0.35f })
            for (const float level : { 0.5f, 1.0e-4f })
            {
                const auto s = settingsWith (false, 0, 1000.0f, feedback, 20000.0f, false, 1.0f);
                Echo echo;
                echo.prepare (48000.0);
                echo.setSettings (s, 120.0);
                auto burst = silence (4800);
                for (size_t i = 0; i < burst.left.size(); ++i)
                    burst.left[i] = burst.right[i] = level * (float) std::sin (twoPi * 440.0 * (double) i / 48000.0);
                run (echo, burst);

                // Every 1024 samples for 20 s: what is still to come above -120 dBFS must be inside the tail told then.
                std::vector<double> told;
                size_t lastHeard = 0;
                constexpr size_t step = 1024;
                for (size_t at = 0; at < 960000; at += step)
                {
                    told.push_back (Echo::tailSeconds (s, echo.getEnvelopeLevel()));
                    const auto out = run (echo, silence (step));
                    for (size_t i = 0; i < step; ++i)
                        if (std::abs (out.left[i]) > Echo::silenceLevel)
                            lastHeard = at + i;
                }
                bool covered = true;
                for (size_t k = 0; k < told.size() && k * step < lastHeard; ++k)
                    covered = covered && told[k] >= (double) (lastHeard - k * step) / 48000.0;
                char text[200];
                std::snprintf (text, sizeof (text), "FEEDBACK %.1f%%, input %.0f dBFS: the tail told covers every repeat still to come (the last %.2f s after the input), and ends at 0",
                               100.0 * feedback, 20.0 * std::log10 (level), (double) lastHeard / 48000.0);
                check (covered && lastHeard > 40000 && told.back() == 0.0, text);
            }
    }

    //==========================================================================
    void clickTests()
    {
        std::printf ("\nClicks\n");
        constexpr double rate = 48000.0;
        char what[256];
        const double seconds = 3.0;
        Stereo tone = silence ((size_t) (seconds * rate));
        for (size_t i = 0; i < tone.left.size(); ++i)
            tone.left[i] = tone.right[i] = 0.25f * (float) std::sin (twoPi * 220.0 * (double) i / rate);
        const auto settled = (size_t) (1.0 * rate);   // the measurements start after the first repeats have built up

        struct Case
        {
            const char* name;
            EchoSettings low, high;
            double bpmLow, bpmHigh;
            std::function<void (Echo&, size_t)> move;
        };
        const auto base = settingsWith (false, 4, 300.0f, 0.6f, 6000.0f, true, 0.5f);
        auto lowTime = base, highTime = base;
        lowTime.timeMs = 300.0f;
        highTime.timeMs = 420.0f;
        auto synced = base;
        synced.sync = true;
        const std::vector<Case> cases {
            { "TIME swept 300 -> 420 -> 300 ms over 1.5 s", lowTime, highTime, 120.0, 120.0,
              [lowTime] (Echo& e, size_t start)
              {
                  auto s = lowTime;
                  const double t = (double) start / rate - 1.0;
                  const double u = t <= 0.0 ? 0.0 : t < 0.75 ? t / 0.75 : t < 1.5 ? 2.0 - t / 0.75 : 0.0;
                  s.timeMs = (float) (300.0 + 120.0 * u);
                  e.setSettings (s, 120.0);
              } },
            { "TIME jumped 300 -> 420 ms", lowTime, highTime, 120.0, 120.0,
              [lowTime, highTime] (Echo& e, size_t start) { e.setSettings ((double) start / rate < 1.5 ? lowTime : highTime, 120.0); } },
            { "tempo 120 -> 90 -> 140 BPM, 1/8 dotted", synced, synced, 140.0, 90.0,
              [synced] (Echo& e, size_t start)
              {
                  const double t = (double) start / rate;
                  e.setSettings (synced, t < 1.3 ? 120.0 : t < 2.0 ? 90.0 : 140.0);
              } },
        };
        for (const auto& c : cases)
        {
            Echo lowEcho, highEcho, moving;
            for (auto* e : { &lowEcho, &highEcho, &moving })
                e->prepare (rate);
            lowEcho.setSettings (c.low, c.bpmLow);
            highEcho.setSettings (c.high, c.bpmHigh);
            moving.setSettings (c.low, 120.0);
            const auto low = run (lowEcho, tone), high = run (highEcho, tone);
            const auto moved = run (moving, tone, c.move);
            const float steady = std::max (largestStep (low.left, settled, low.left.size()), largestStep (high.left, settled, high.left.size()));
            const float limit = 1.1f * steady * (float) (1.0 + Echo::maxGlideRate);
            const float step = std::max (largestStep (moved.left, settled, moved.left.size()), largestStep (moved.right, settled, moved.right.size()));

            // What a hard switch would do: the steady low output, then the high one from 2 s.
            const auto at = (size_t) (2.0 * rate);
            const float hard = std::max (largestStep (low.left, settled, at), std::abs (high.left[at] - low.left[at - 1]));
            std::snprintf (what, sizeof (what), "%s: largest step %.4f, limit %.4f (steady %.4f; a hard switch steps %.4f)",
                           c.name, step, limit, steady, hard);
            check (step <= limit, what);
        }

        // MIX, FEEDBACK, TONE and PING-PONG turned while it sounds: held to the steady settings' own steps.
        Echo still, turned;
        still.prepare (rate);
        turned.prepare (rate);
        still.setSettings (base, 120.0);
        turned.setSettings (base, 120.0);
        auto loud = base;
        loud.mix = 1.0f;
        loud.feedback = 0.9f;
        loud.toneHz = 20000.0f;
        Echo loudEcho;
        loudEcho.prepare (rate);
        loudEcho.setSettings (loud, 120.0);
        const auto a = run (still, tone), b = run (loudEcho, tone);
        const auto c = run (turned, tone, [base, loud] (Echo& e, size_t start)
        {
            const double t = (double) start / rate;
            auto s = t < 1.2 ? base : t < 1.6 ? loud : base;
            s.pingPong = t < 2.2 || t > 2.6;
            e.setSettings (s, 120.0);
        });
        const float steady = std::max ({ largestStep (a.left, settled, a.left.size()), largestStep (b.left, settled, b.left.size()),
                                         largestStep (a.right, settled, a.right.size()), largestStep (b.right, settled, b.right.size()) });
        const float step = std::max (largestStep (c.left, settled, c.left.size()), largestStep (c.right, settled, c.right.size()));
        std::snprintf (what, sizeof (what), "MIX, FEEDBACK, TONE and PING-PONG turned while it sounds: largest step %.4f (steady: %.4f)", step, steady);
        check (step <= 1.1f * steady, what);
    }

    //==========================================================================
    void resetAndRangeTests()
    {
        std::printf ("\nReset and range\n");
        char what[256];
        {
            constexpr double rate = 48000.0;
            Echo echo;
            echo.prepare (rate);
            echo.setSettings (settingsWith (false, 0, 500.0f, 0.9f, 6000.0f, true, 1.0f), 120.0);
            Stereo tone = silence ((size_t) rate);
            for (size_t i = 0; i < tone.left.size(); ++i)
                tone.left[i] = tone.right[i] = 0.5f * (float) std::sin (twoPi * 330.0 * (double) i / rate);
            run (echo, tone);
            echo.reset();
            const auto after = run (echo, silence ((size_t) (2.0 * rate)));
            check (energy (after.left, 0, 1.0e9) == 0.0 && energy (after.right, 0, 1.0e9) == 0.0, "reset(): the lines are silent (2 s of exact zeros after it)");
        }
        for (const float tone : { Echo::minToneHz, Echo::maxToneHz })
            for (const float ms : { Echo::minTimeMs, Echo::maxTimeMs })
            {
                constexpr double rate = 192000.0;
                Echo echo;
                echo.prepare (rate);
                echo.setSettings (settingsWith (false, 0, ms, Echo::maxFeedback, tone, true, 1.0f), 120.0);
                std::mt19937 random (3);
                std::uniform_real_distribution<float> uniform (-8.0f, 8.0f);
                Stereo noise = silence ((size_t) (3.0 * rate));
                for (size_t i = 0; i < (size_t) (2.0 * rate); ++i)
                {
                    noise.left[i] = uniform (random);
                    noise.right[i] = uniform (random);
                }
                const auto out = run (echo, noise);
                // The wet signal is the output less the input: to within the rounding of a sum near 8 (2^-20).
                bool finite = true;
                double wetPeak = 0.0;
                for (size_t i = 0; i < out.left.size(); ++i)
                {
                    finite = finite && std::isfinite (out.left[i]) && std::isfinite (out.right[i]);
                    wetPeak = std::max ({ wetPeak, (double) std::abs (out.left[i] - noise.left[i]), (double) std::abs (out.right[i] - noise.right[i]) });
                }
                std::snprintf (what, sizeof (what), "192 kHz, TIME %.0f ms, TONE %.0f Hz, FEEDBACK 95%%, ping-pong, +18 dB noise: finite, wet peak %.7f (ceiling %.1f)",
                               ms, tone, wetPeak, Echo::clipCeiling);
                check (finite && wetPeak <= Echo::clipCeiling + 1.0e-6, what);
            }
    }

    //==========================================================================
    void setParameter (juce::AudioProcessor& p, const juce::String& id, float value)
    {
        for (auto* param : p.getParameters())
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param); ranged != nullptr && ranged->getParameterID() == id)
                ranged->setValueNotifyingHost (ranged->convertTo0to1 (value));
    }

    void processorTests()
    {
        std::printf ("\nThrough the processor\n");
        char what[256];
        constexpr double rate = 48000.0;
        constexpr int hostBlock = 256;
        auto p = std::make_unique<NeonSynthProcessor>();
        setParameter (*p, "release", 0.05f);
        const double tailWithout = p->getTailLengthSeconds();
        setParameter (*p, "echoSync", 0.0f);
        setParameter (*p, "echoTime", 60.0f);
        setParameter (*p, "echoFeedback", 95.0f);
        setParameter (*p, "echoTone", 20000.0f);
        setParameter (*p, "echoMix", 100.0f);
        const double reported = p->getTailLengthSeconds();
        p->setRateAndBufferSizeDetails (rate, hostBlock);
        p->prepareToPlay (rate, hostBlock);

        const double noteSeconds = 0.3;
        const auto total = (juce::int64) ((noteSeconds + reported + 2.0) * rate);
        juce::AudioBuffer<float> buffer (2, hostBlock);
        juce::MidiBuffer midi;
        juce::int64 last = 0;
        for (juce::int64 start = 0; start < total; start += hostBlock)
        {
            midi.clear();
            if (start == 0)
                midi.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 127), 0);
            const auto off = (juce::int64) (noteSeconds * rate);
            if (off >= start && off < start + hostBlock)
                midi.addEvent (juce::MidiMessage::noteOff (1, 48), (int) (off - start));
            p->processBlock (buffer, midi);
            for (int i = 0; i < hostBlock; ++i)
                if (std::abs (buffer.getSample (0, i)) > Echo::silenceLevel || std::abs (buffer.getSample (1, i)) > Echo::silenceLevel)
                    last = start + i;
        }
        const double measured = (double) last / rate - noteSeconds;
        std::snprintf (what, sizeof (what), "TIME 60 ms, FEEDBACK 95%%, TONE 20 kHz, MIX 100%%: under -120 dBFS %.2f s after note-off; getTailLengthSeconds() %.2f s (%.2f with the echo off)",
                       measured, reported, tailWithout);
        check (measured > 1.0 && measured <= reported && std::abs (reported - tailWithout - Echo::tailSeconds ({ false, 4, 60.0f, 0.95f, 20000.0f, true, 1.0f })) < 1.0e-6, what);

        // Echoes sounding, then a host reset: silence.
        for (juce::int64 start = 0; start < (juce::int64) (0.5 * rate); start += hostBlock)
        {
            midi.clear();
            if (start == 0)
                midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 127), 0);
            if (start == (juce::int64) hostBlock * 20)
                midi.addEvent (juce::MidiMessage::allNotesOff (1), 0);
            p->processBlock (buffer, midi);
        }
        p->reset();
        double after = 0.0;
        midi.clear();
        for (juce::int64 start = 0; start < (juce::int64) (1.0 * rate); start += hostBlock)
        {
            p->processBlock (buffer, midi);
            for (int i = 0; i < hostBlock; ++i)
                after = std::max ({ after, (double) std::abs (buffer.getSample (0, i)), (double) std::abs (buffer.getSample (1, i)) });
        }
        std::snprintf (what, sizeof (what), "the note released, then the host's reset() while its echoes sound: the next 1 s peaks at %.1f dBFS (the lines were cleared)", db (after));
        check (after == 0.0, what);
        p->releaseResources();
    }
}

namespace
{
    /** The Standalone on a one-channel device (decision D9): the effects run on a stereo copy, in
        chunks of the scratch buffer's size, and the bus gets the mean of the two sides after GAIN
        and the clipper. A block longer than the scratch exercises the chunking. */
    void monoBusTests()
    {
        std::printf ("\nA mono output\n");
        char what[256];
        constexpr double rate = 48000.0;
        constexpr int hostBlock = 1200;   // more than the processor's 512-sample effects scratch
        std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
        check (p != nullptr && dynamic_cast<NeonSynthProcessor*> (p.get()) != nullptr, "createPluginFilter makes a NeonSynthProcessor");
        if (p == nullptr)
            return;

        auto layout = p->getBusesLayout();
        layout.outputBuses.getReference (0) = juce::AudioChannelSet::mono();
        const bool monoOk = p->checkBusesLayoutSupported (layout) && p->setBusesLayout (layout);
        auto quad = layout;
        quad.outputBuses.getReference (0) = juce::AudioChannelSet::quadraphonic();
        auto stereo = layout;
        stereo.outputBuses.getReference (0) = juce::AudioChannelSet::stereo();
        check (monoOk && p->checkBusesLayoutSupported (stereo) && ! p->checkBusesLayoutSupported (quad),
               "the output may be mono or stereo, not quadraphonic");

        setParameter (*p, "echoSync", 0.0f);
        setParameter (*p, "echoTime", 100.0f);
        setParameter (*p, "echoFeedback", 50.0f);
        setParameter (*p, "echoMix", 100.0f);
        setParameter (*p, "chorusMix", 50.0f);
        setParameter (*p, "release", 0.01f);
        setParameter (*p, "decay", 0.02f);
        setParameter (*p, "sustain", 0.0f);
        p->setRateAndBufferSizeDetails (rate, hostBlock);
        p->prepareToPlay (rate, hostBlock);

        juce::AudioBuffer<float> buffer (1, hostBlock);
        juce::MidiBuffer midi;
        std::vector<float> out;
        for (int b = 0; b < 40; ++b)   // 1 s
        {
            midi.clear();
            if (b == 0)
                midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 127), 0);
            if (b == 1)
                midi.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
            buffer.clear();
            p->processBlock (buffer, midi);
            out.insert (out.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + hostBlock);
        }
        bool finite = true;
        float peak = 0.0f;
        for (float v : out)
        {
            finite = finite && std::isfinite (v);
            peak = std::max (peak, std::abs (v));
        }
        // The note (20 ms of decay) is long gone by 300 ms; the repeats every 100 ms are not.
        const auto level = [&out] (double from, double to)
        {
            float m = 0.0f;
            for (auto i = (size_t) (from * rate); i < (size_t) (to * rate) && i < out.size(); ++i)
                m = std::max (m, std::abs (out[i]));
            return m;
        };
        const float repeats = level (0.3, 0.6), early = level (0.0, 0.1);
        std::snprintf (what, sizeof (what), "on a mono bus in blocks of %d: finite, peak %.1f dBFS, repeats at 0.3-0.6 s %.1f dB under the note",
                       hostBlock, db (peak), db (early) - db (repeats));
        check (finite && peak > 0.0f && peak <= 1.0f && repeats > 1.0e-4f && repeats < early, what);
        p->releaseResources();
    }

    /** v1.16.1: the mono bus keeps the level. The same note, width 0 and every effect off, rendered on
        a stereo output and on a mono one: the mono sample is the mean of the two effect sides, which
        are the same signal, so the mono output's level is the stereo output's (within 0.1 dB, and
        sample for sample to rounding). */
    void monoLevelTests()
    {
        std::printf ("\nThe mono bus's level\n");
        char what[256];
        constexpr double rate = 48000.0;
        constexpr int hostBlock = 1200;
        constexpr int blocks = 20;   // 0.5 s

        const auto render = [&] (bool mono)
        {
            std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
            std::vector<float> out;
            if (p == nullptr)
                return out;
            auto layout = p->getBusesLayout();
            layout.outputBuses.getReference (0) = mono ? juce::AudioChannelSet::mono() : juce::AudioChannelSet::stereo();
            p->setBusesLayout (layout);
            setParameter (*p, "width", 0.0f);
            setParameter (*p, "chorusMix", 0.0f);
            setParameter (*p, "echoMix", 0.0f);
            setParameter (*p, "reverbMix", 0.0f);
            setParameter (*p, "attack", 0.001f);
            setParameter (*p, "sustain", 1.0f);
            p->setRateAndBufferSizeDetails (rate, hostBlock);
            p->prepareToPlay (rate, hostBlock);

            juce::AudioBuffer<float> buffer (mono ? 1 : 2, hostBlock);
            juce::MidiBuffer midi;
            for (int b = 0; b < blocks; ++b)
            {
                midi.clear();
                if (b == 0)
                    midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
                buffer.clear();
                p->processBlock (buffer, midi);
                out.insert (out.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + hostBlock);
            }
            p->releaseResources();
            return out;
        };

        const auto stereo = render (false);
        const auto mono = render (true);
        if (stereo.size() != mono.size() || stereo.empty())
        {
            check (false, "both renders ran");
            return;
        }

        const auto rms = [] (const std::vector<float>& x)
        {
            double sum = 0.0;
            const size_t from = (size_t) (0.1 * rate), to = (size_t) (0.45 * rate);
            for (size_t i = from; i < to; ++i)
                sum += (double) x[i] * x[i];
            return std::sqrt (sum / (double) (to - from));
        };
        float largest = 0.0f;
        for (size_t i = 0; i < stereo.size(); ++i)
            largest = std::max (largest, std::abs (stereo[i] - mono[i]));
        const double stereoRms = rms (stereo), monoRms = rms (mono);
        const double gap = 20.0 * std::log10 (monoRms / stereoRms);
        std::snprintf (what, sizeof (what), "the mono bus's level is the stereo output's: RMS %.1f dBFS against %.1f dBFS (%+.3f dB); largest difference %.1e",
                       20.0 * std::log10 (monoRms), 20.0 * std::log10 (stereoRms), gap, (double) largest);
        check (stereoRms > 1.0e-3 && std::abs (gap) < 0.1 && largest < 1.0e-5f, what);
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;   // the processor's message-thread parts

    activityTests();
    restartTests();
    timingTests();
    pingPongTests();
    decayTests();
    tailTests();
    clickTests();
    resetAndRangeTests();
    processorTests();
    monoBusTests();
    monoLevelTests();

    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "SOME TESTS FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
