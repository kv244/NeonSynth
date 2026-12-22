// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    The reverb of v1.15.1 (dsp/Reverb.h, the FDN, on the summed voices in NeonSynthProcessor).

    The stage alone:
      - activity: inactive at MIX 0; active above 0; after MIX returns to 0 it stays active until
        its fade (20 ms) has ended, then goes inactive;
      - decay: T60 from a late-tail fit (energy in dB per 50 ms block between 0.5 T and 2 T of an
        impulse response) at SIZE 0, 50 and 100%, each within 10% of decaySeconds(SIZE);
      - damping: the band above 3 kHz falls faster than the band below it at DAMPING 100%, and
        faster than it does at DAMPING 0%;
      - tail: after tailSeconds() the wet sound is under -120 dBFS at every SIZE and DAMPING;
        maxTailSeconds is the tail at SIZE 100%;
      - stability: finite and bounded at 44.1 and 192 kHz at SIZE 100% and DAMPING 0, and the
        level falls away once the input stops;
      - stereo: a left impulse reaches both sides, and the two wet sides of independent noise
        are decorrelated;
      - the Hadamard transform keeps energy (each basis vector has unit length after it);
      - clicks: moving MIX and SIZE while noise plays steps no more than 1.5 x the steady sound's
        own largest step;
      - reset: after reset(), silence in gives silence out;
      - level: at MIX 100% and SIZE 50%, the wet sound sits between 2 and 10 dB under the dry.
    Through the processor:
      - the three parameters exist, and the tail reported to the host includes the room at MIX
        above 0 (by about tailSeconds(SIZE 100%)).

    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target ReverbTests
    Run the resulting ReverbTests executable; it exits non-zero on failure.
*/
#include "plugin/NeonSynthProcessor.h"
#include "dsp/Reverb.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <random>
#include <vector>

namespace
{
    int failures = 0;

    void check (bool condition, const juce::String& what)
    {
        std::printf ("  %s  %s\n", condition ? "PASS" : "FAIL", what.toRawUTF8());
        if (! condition)
            ++failures;
    }

    constexpr double rate = 48000.0;
    constexpr size_t block = 256;
    constexpr double twoPi = juce::MathConstants<double>::twoPi;

    double db (double level) { return 20.0 * std::log10 (std::max (level, 1.0e-12)); }

    /** Runs left and right through the stage in blocks, setSettings before each, as the processor does. */
    void run (FdnReverb& r, const ReverbSettings& s, std::vector<float>& left, std::vector<float>& right)
    {
        for (size_t start = 0; start < left.size(); start += block)
        {
            r.setSettings (s);
            const auto n = std::min (block, left.size() - start);
            r.process (left.data() + start, right.data() + start, (int) n);
        }
    }

    /** The output of an impulse at the start, for `seconds`, at MIX 100%. */
    void impulseResponse (double sampleRate, double seconds, const ReverbSettings& s, std::vector<float>& left, std::vector<float>& right)
    {
        FdnReverb r;
        r.prepare (sampleRate);
        const auto n = (size_t) (seconds * sampleRate);
        left.assign (n, 0.0f);
        right.assign (n, 0.0f);
        left[0] = 1.0f;
        right[0] = 1.0f;
        run (r, s, left, right);
    }

    /** Mean-square level in dB of x over [from, to) samples. */
    double levelDb (const std::vector<float>& x, size_t from, size_t to)
    {
        double sum = 0.0;
        for (size_t i = from; i < to; ++i)
            sum += (double) x[i] * (double) x[i];
        return 10.0 * std::log10 (std::max (sum / (double) (to - from), 1.0e-30));
    }

    /** T60 from a late-tail fit: the energy of each 50 ms block between 0.5 T and 2 T, against time. */
    double measureT60 (float size)
    {
        const double target = FdnReverb::decaySeconds (size);
        std::vector<float> left, right;
        impulseResponse (rate, 2.5 * target + 0.2, { size, 0.0f, 1.0f }, left, right);

        const size_t blockLen = (size_t) (0.05 * rate);
        std::vector<double> xs, ys;
        for (double t = 0.5 * target; t + 0.05 <= 2.0 * target; t += 0.05)
        {
            const auto from = (size_t) (t * rate);
            xs.push_back (t + 0.025);
            ys.push_back (levelDb (left, from, from + blockLen));
        }
        // Least-squares slope of dB against seconds.
        const double n = (double) xs.size();
        double sx = 0.0, sy = 0.0, sxx = 0.0, sxy = 0.0;
        for (size_t i = 0; i < xs.size(); ++i)
        {
            sx += xs[i]; sy += ys[i]; sxx += xs[i] * xs[i]; sxy += xs[i] * ys[i];
        }
        const double slope = (n * sxy - sx * sy) / (n * sxx - sx * sx);
        return -60.0 / slope;
    }

    /** One-pole low-pass at fc, used to split the damping's bands. */
    std::vector<float> lowpass (const std::vector<float>& x, double fc)
    {
        const double a = 1.0 - std::exp (-twoPi * fc / rate);
        std::vector<float> y (x.size());
        double state = 0.0;
        for (size_t i = 0; i < x.size(); ++i)
        {
            state += a * ((double) x[i] - state);
            y[i] = (float) state;
        }
        return y;
    }

    double energy (const std::vector<float>& x, double fromSeconds, double toSeconds)
    {
        double sum = 0.0;
        for (size_t i = (size_t) (fromSeconds * rate); i < (size_t) (toSeconds * rate); ++i)
            sum += (double) x[i] * (double) x[i];
        return sum;
    }

    /** The band above 3 kHz: the signal less its low-pass. */
    std::vector<float> highBand (const std::vector<float>& x)
    {
        auto high = lowpass (x, 3000.0);
        for (size_t i = 0; i < x.size(); ++i)
            high[i] = x[i] - high[i];
        return high;
    }

    /** How far the band fell in dB between 0.05 s and 0.25 s after the impulse. */
    double bandDropDb (const std::vector<float>& band)
    {
        return 10.0 * std::log10 (energy (band, 0.05, 0.10) / energy (band, 0.25, 0.30));
    }

    void setParam (juce::AudioProcessor& p, const juce::String& id, float value)
    {
        for (auto* param : p.getParameters())
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
                if (ranged->getParameterID() == id)
                    ranged->setValueNotifyingHost (ranged->convertTo0to1 (value));
    }

    /** The pass: stage tests for activity, decay, damping, tail, stability, stereo, energy, clicks, reset and level. */
    void stageTests()
    {
        std::printf ("Activity\n");
        {
            FdnReverb r;
            r.prepare (rate);
            r.setSettings ({ 0.5f, 0.4f, 0.0f });
            check (! r.isActive(), "at MIX 0 the stage is inactive");

            r.setSettings ({ 0.5f, 0.4f, 0.5f });
            std::vector<float> l (block, 0.0f), rr (block, 0.0f);
            r.process (l.data(), rr.data(), (int) block);
            check (r.isActive(), "at MIX above 0 it is active (after one block: the fade has started)");

            r.setSettings ({ 0.5f, 0.4f, 0.0f });
            for (int i = 0; i < (int) (0.01 * rate / block); ++i)
                r.process (l.data(), rr.data(), (int) block);
            check (r.isActive(), "turned to MIX 0 it stays active until the fade has ended");

            for (int i = 0; i < (int) (0.1 * rate / block); ++i)
                r.process (l.data(), rr.data(), (int) block);
            check (! r.isActive(), "after the fade (100 ms at 48 kHz) it is inactive again");
        }
        {
            std::vector<float> left, right;
            impulseResponse (rate, 0.5, { 0.5f, 0.4f, 1.0f }, left, right);
            check (levelDb (left, (size_t) (0.1 * rate), (size_t) (0.5 * rate)) > -80.0, "an impulse produces a reverb");
        }

        std::printf ("Decay (late-tail fit, 48 kHz)\n");
        for (const float size : { 0.0f, 0.5f, 1.0f })
        {
            const double target = FdnReverb::decaySeconds (size);
            const double measured = measureT60 (size);
            check (std::abs (measured - target) / target < 0.10,
                   juce::String::formatted ("SIZE %3.0f%%: T60 %.2f s, target %.2f s, within 10%%", size * 100.0, measured, target));
        }

        std::printf ("Damping (bands split at 3 kHz)\n");
        {
            std::vector<float> left0, right0, left100, right100;
            impulseResponse (rate, 0.35, { 0.5f, 0.0f, 1.0f }, left0, right0);
            impulseResponse (rate, 0.35, { 0.5f, 1.0f, 1.0f }, left100, right100);
            const auto high0 = bandDropDb (highBand (left0));
            const auto low0 = bandDropDb (lowpass (left0, 3000.0));
            const auto high100 = bandDropDb (highBand (left100));
            const auto low100 = bandDropDb (lowpass (left100, 3000.0));
            std::printf ("        high band 0%%: %.1f dB, low band 0%%: %.1f dB; high band 100%%: %.1f dB, low band 100%%: %.1f dB\n",
                         high0, low0, high100, low100);
            check (high100 > low100 + 3.0, "DAMPING 100%: the highs die much sooner than the lows");
            check (high100 > high0 + 3.0, "the highs die sooner at DAMPING 100% than at 0%");
        }

        std::printf ("Tail\n");
        {
            bool allQuiet = true;
            float worst = 0.0f;
            for (const float size : { 0.0f, 0.5f, 1.0f })
                for (const float damping : { 0.0f, 1.0f })
                {
                    const ReverbSettings s { size, damping, 1.0f };
                    const double tail = FdnReverb::tailSeconds (s);
                    std::vector<float> left, right;
                    impulseResponse (rate, tail + 0.2, s, left, right);
                    const float peak = [&] { float m = 0.0f; for (size_t i = (size_t) (tail * rate); i < left.size(); ++i) m = std::max (m, std::abs (left[i])); return m; }();
                    worst = std::max (worst, peak);
                    allQuiet = allQuiet && peak < 1.0e-6f;
                }
            check (allQuiet, juce::String::formatted ("after tailSeconds() the wet sound is under -120 dBFS at every SIZE and DAMPING (worst %.2f dBFS)", db (worst)));
            check (std::abs (FdnReverb::tailSeconds ({ 1.0f, 0.0f, 1.0f }) - FdnReverb::maxTailSeconds) < 1.0e-9,
                   "maxTailSeconds is the tail at SIZE 100%");
        }

        std::printf ("Stability\n");
        for (const double sr : { 44100.0, 192000.0 })
        {
            FdnReverb r;
            r.prepare (sr);
            std::mt19937 rng (5);
            std::uniform_real_distribution<float> dist (-1.0f, 1.0f);
            // Ten seconds: the input stops at 1 s, and at SIZE 100% (T60 6 s) the level
            // needs about 6 s to fall 60 dB, so the last half second must come well after that.
            const auto n = (size_t) (10.0 * sr);
            std::vector<float> left (n, 0.0f), right (n, 0.0f);
            for (size_t i = 0; i < (size_t) sr; ++i)
            {
                left[i] = dist (rng);
                right[i] = dist (rng);
            }
            run (r, { 1.0f, 0.0f, 1.0f }, left, right);
            const bool finite = std::all_of (left.begin(), left.end(), [] (float v) { return std::isfinite (v); })
                             && std::all_of (right.begin(), right.end(), [] (float v) { return std::isfinite (v); });
            float peak = 0.0f;
            for (size_t i = 0; i < n; ++i)
                peak = std::max (peak, std::max (std::abs (left[i]), std::abs (right[i])));
            check (finite && peak < 100.0f,
                   juce::String::formatted ("%.0f Hz, SIZE 100%%, DAMPING 0, MIX 100%%: finite, peak %.2f dBFS", sr, db (peak)));
            check (levelDb (left, n - (size_t) (0.5 * sr), n) < -60.0, "the level falls away once the input stops (last half second under -60 dB)");
        }

        std::printf ("Stereo\n");
        {
            // A left-only impulse must reach the right side too.
            FdnReverb r;
            r.prepare (rate);
            std::vector<float> l ((size_t) rate, 0.0f), rr ((size_t) rate, 0.0f);
            l[0] = 1.0f;
            run (r, { 0.5f, 0.4f, 1.0f }, l, rr);
            check (levelDb (rr, (size_t) (0.05 * rate), (size_t) (0.5 * rate)) > -80.0, "a left impulse reaches the right side");

            FdnReverb s;
            s.prepare (rate);
            std::mt19937 rng (3);
            std::uniform_real_distribution<float> dist (-0.1f, 0.1f);
            const auto n = (size_t) (4.0 * rate);
            std::vector<float> inL (n), inR (n), outL (n), outR (n);
            for (size_t i = 0; i < n; ++i)
            {
                inL[i] = outL[i] = dist (rng);
                inR[i] = outR[i] = dist (rng);
            }
            run (s, { 0.5f, 0.4f, 1.0f }, outL, outR);
            std::vector<float> wetL (n), wetR (n);
            for (size_t i = 0; i < n; ++i)
            {
                wetL[i] = outL[i] - inL[i];
                wetR[i] = outR[i] - inR[i];
            }
            const size_t from = n - (size_t) rate;
            double ab = 0.0, aa = 0.0, bb = 0.0, ma = 0.0, mb = 0.0;
            for (size_t i = from; i < n; ++i) { ma += wetL[i]; mb += wetR[i]; }
            const double cnt = (double) (n - from);
            ma /= cnt; mb /= cnt;
            for (size_t i = from; i < n; ++i)
            {
                const double x = wetL[i] - ma, y = wetR[i] - mb;
                ab += x * y; aa += x * x; bb += y * y;
            }
            const double correlation = ab / std::sqrt (aa * bb);
            check (std::abs (correlation) < 0.5, juce::String::formatted ("the two wet sides of independent noise are decorrelated: correlation %.2f", correlation));

            const double wetDb = levelDb (wetL, from, n), dryDb = levelDb (inL, from, n);
            check (wetDb - dryDb > -10.0 && wetDb - dryDb < -2.0,
                   juce::String::formatted ("at MIX 100%% the wet sound is -10 to -2 dB under the dry (noise, SIZE 50%%: %.1f dB)", wetDb - dryDb));
        }

        std::printf ("Feedback matrix\n");
        {
            bool unit = true;
            for (int k = 0; k < FdnReverb::lines; ++k)
            {
                std::array<float, FdnReverb::lines> e {};
                e[(size_t) k] = 1.0f;
                FdnReverb::hadamard (e);
                double sum = 0.0;
                for (auto v : e)
                    sum += (double) v * (double) v;
                unit = unit && std::abs (sum - 1.0) < 1.0e-5;
            }
            check (unit, "the Hadamard transform keeps energy: each basis vector has unit length after it");
        }

        std::printf ("Clicks\n");
        {
            // Steady noise at SIZE 50%, MIX 100%; then MIX and SIZE move, as the knobs would.
            FdnReverb r;
            r.prepare (rate);
            std::mt19937 rng (9);
            std::uniform_real_distribution<float> dist (-0.3f, 0.3f);
            const auto n = (size_t) (5.0 * rate);
            std::vector<float> left (n), right (n);
            for (size_t i = 0; i < n; ++i)
            {
                left[i] = dist (rng);
                right[i] = dist (rng);
            }
            const auto moveStart = (size_t) (3.0 * rate), moveEnd = (size_t) (4.0 * rate);
            for (size_t start = 0; start < n; start += block)
            {
                const auto n2 = std::min (block, n - start);
                float t = 0.0f;
                if (start >= moveStart && start < moveEnd)
                    t = (float) (start - moveStart) / (float) (moveEnd - moveStart);
                const bool moving = start >= moveStart && start < moveEnd;
                r.setSettings ({ moving ? 0.5f + 0.5f * t : 0.5f, 0.4f, moving ? 1.0f - 0.5f * t : 1.0f });
                r.process (left.data() + start, right.data() + start, (int) n2);
            }
            const auto largestStep = [&] (size_t from, size_t to)
            {
                float m = 0.0f;
                for (size_t i = std::max<size_t> (from, 1); i < to; ++i)
                    m = std::max (m, std::abs (left[i] - left[i - 1]));
                return m;
            };
            const float steady = largestStep ((size_t) (2.0 * rate), moveStart);
            const float moved = largestStep (moveStart, moveEnd);
            std::printf ("        largest step while moving %.4f, steady %.4f\n", moved, steady);
            check (moved < 1.5f * steady, "MIX and SIZE moved over a second step no more than 1.5x the steady sound's largest step");
        }

        std::printf ("Reset and ranges\n");
        {
            FdnReverb r;
            r.prepare (rate);
            std::vector<float> left ((size_t) rate, 0.0f), right ((size_t) rate, 0.0f);
            left[0] = right[0] = 1.0f;
            run (r, { 0.5f, 0.4f, 1.0f }, left, right);
            r.reset();
            std::vector<float> zl ((size_t) rate, 0.0f), zr ((size_t) rate, 0.0f);
            run (r, { 0.5f, 0.4f, 1.0f }, zl, zr);
            float peak = 0.0f;
            for (size_t i = 0; i < zl.size(); ++i)
                peak = std::max (peak, std::max (std::abs (zl[i]), std::abs (zr[i])));
            check (peak == 0.0f, "reset() leaves nothing behind: silence in, silence out afterwards");
        }

        std::printf ("MIX to 0 and back (v1.18.3)\n");
        for (const double sampleRate : { 44100.0, 48000.0, 192000.0 })
            for (const float size : { 0.0f, 0.5f, 1.0f })
            {
                // Noise plays, MIX goes to 0 (the stage fades out and is skipped), then comes back.
                FdnReverb used, empty;
                for (auto* r : { &used, &empty })
                {
                    r->setSettings ({ size, 0.4f, 0.0f });   // before prepare(): no glide from the default SIZE
                    r->prepare (sampleRate);
                }
                std::mt19937 rng (7);
                std::uniform_real_distribution<float> dist (-0.5f, 0.5f);
                const auto feed = [&] (FdnReverb& r, double seconds, float mix, bool noise)
                {
                    std::vector<float> left ((size_t) (seconds * sampleRate), 0.0f), right (left.size(), 0.0f);
                    if (noise)
                        for (size_t i = 0; i < left.size(); ++i)
                        {
                            left[i] = dist (rng);
                            right[i] = dist (rng);
                        }
                    for (size_t start = 0; start < left.size(); start += block)
                    {
                        r.setSettings ({ size, 0.4f, mix });
                        if (r.isActive())   // as the processor does
                            r.process (left.data() + start, right.data() + start, (int) std::min (block, left.size() - start));
                    }
                    return left;
                };
                feed (used, 0.7, 1.0f, true);
                feed (used, 0.3, 0.0f, false);
                float peak = 0.0f;
                for (const float x : feed (used, 1.0, 1.0f, false))
                    peak = std::max (peak, std::abs (x));
                check (peak == 0.0f, juce::String::formatted ("%.1f kHz, SIZE %.0f%%: the old room does not come back", sampleRate / 1000.0, 100.0 * size));

                // ... and what it then plays is a new room's sound, sample for sample.
                feed (used, 0.3, 0.0f, false);
                feed (empty, 0.3, 0.0f, false);
                rng.seed (11);
                const auto a = feed (used, 1.0, 1.0f, true);
                rng.seed (11);
                const auto b = feed (empty, 1.0, 1.0f, true);
                double worst = 0.0;
                for (size_t i = 0; i < a.size(); ++i)
                    worst = std::max (worst, (double) std::abs (a[i] - b[i]));
                check (worst == 0.0, juce::String::formatted ("    and it sounds as a room never used (largest difference %.1e)", worst));
            }
    }

    void processorTests()
    {
        std::printf ("Through the processor\n");
        NeonSynthProcessor p;
        p.prepareToPlay (rate, (int) block);
        bool present = true;
        for (const auto* id : { "reverbSize", "reverbDamping", "reverbMix" })
        {
            bool found = false;
            for (auto* param : p.getParameters())
                if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param))
                    found = found || ranged->getParameterID() == id;
            present = present && found;
        }
        check (present, "the reverb's parameters exist (reverbSize, reverbDamping, reverbMix)");

        setParam (p, "reverbMix", 0.0f);
        const double tailOff = p.getTailLengthSeconds();
        setParam (p, "reverbMix", 100.0f);
        setParam (p, "reverbSize", 100.0f);
        const double tailOn = p.getTailLengthSeconds();
        check (tailOn - tailOff > FdnReverb::maxTailSeconds - 0.5,
               juce::String::formatted ("getTailLengthSeconds() includes the room at MIX above 0 (%.1f s more at SIZE 100%%)", tailOn - tailOff));
    }
}

int main()
{
    std::printf ("ReverbTests (v1.15.1)\n");
    stageTests();
    processorTests();
    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "SOME TESTS FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
