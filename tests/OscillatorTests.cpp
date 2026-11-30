// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    Unit tests for the voice's band-limited oscillators: PolyBlepOscillator
    and RandomStepOscillator (the Random source), including how much less
    they alias than the pre-v1.6.0 oscillator. v1.15.0: CUSTOM's tables (Wavetable.h):
    sanitise(), the one scale of build() (silence, added harmonics, a wave scaled down to
    maxPeak), rebuilding, the guard points and reads, and the oscillator playing a set.

    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target OscillatorTests
    Run the resulting OscillatorTests executable; it exits non-zero on failure.
*/
#include <juce_audio_basics/juce_audio_basics.h>
#include "dsp/Oscillator.h"
#include <cstdio>
#include <cmath>
#include <vector>
#include <algorithm>
#include <limits>

namespace
{
    int failures = 0;

    void check (bool condition, const char* what)
    {
        std::printf ("  %s  %s\n", condition ? "PASS" : "FAIL", what);
        if (! condition)
            ++failures;
    }

    constexpr double testSampleRate = 48000.0;

    // ── Aliasing measurement ────────────────────────────────────────────

    /** In-place radix-2 FFT (n a power of two); enough for the tests, not tuned. */
    void fft (std::vector<double>& re, std::vector<double>& im)
    {
        const size_t n = re.size();
        for (size_t i = 1, j = 0; i < n; ++i)
        {
            size_t bit = n >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) { std::swap (re[i], re[j]); std::swap (im[i], im[j]); }
        }
        for (size_t len = 2; len <= n; len <<= 1)
        {
            const double a = -juce::MathConstants<double>::twoPi / (double) len;
            for (size_t i = 0; i < n; i += len)
                for (size_t k = 0; k < len / 2; ++k)
                {
                    const double c = std::cos (a * (double) k), s = std::sin (a * (double) k);
                    const double xr = re[i + k + len / 2] * c - im[i + k + len / 2] * s;
                    const double xi = re[i + k + len / 2] * s + im[i + k + len / 2] * c;
                    re[i + k + len / 2] = re[i + k] - xr;  im[i + k + len / 2] = im[i + k] - xi;
                    re[i + k] += xr;                       im[i + k] += xi;
                }
        }
    }

    /**
        Energy of x away from the harmonics of hz, relative to its total energy, in dB.
        Harmonics above Nyquist fold back between the real ones, so for a periodic wave
        this is its aliasing (plus a little window leakage, the same for every wave).
    */
    double aliasingDb (const std::vector<float>& x, double hz, double rate)
    {
        const size_t n = x.size();
        std::vector<double> re (n), im (n, 0.0);
        for (size_t i = 0; i < n; ++i)   // Blackman-Harris: low leakage, so only real aliases count
        {
            const double p = juce::MathConstants<double>::twoPi * (double) i / (double) (n - 1);
            re[i] = x[i] * (0.35875 - 0.48829 * std::cos (p) + 0.14128 * std::cos (2 * p) - 0.01168 * std::cos (3 * p));
        }
        fft (re, im);
        double total = 0.0, off = 0.0;
        for (size_t k = 1; k < n / 2; ++k)
        {
            const double e = re[k] * re[k] + im[k] * im[k], f = (double) k * rate / (double) n;
            const double h = f / hz, nearest = std::round (h);
            total += e;
            if (nearest < 1.0 || std::abs (h - nearest) * hz > 6.0 * rate / (double) n)   // more than 6 bins from a harmonic
                off += e;
        }
        return 10.0 * std::log10 (off / total);
    }

    /** The pre-v1.6.0 oscillator (2-point PolyBLEP, naive triangle), kept as the reference. */
    float oldOscillator (int waveform, float t, float dt)
    {
        const auto blep = [] (float u, float d)
        {
            if (u < d)        { u /= d;          return u + u - u * u - 1.0f; }
            if (u > 1.0f - d) { u = (u - 1.0f) / d; return u * u + u + u + 1.0f; }
            return 0.0f;
        };
        switch (waveform)
        {
            case PolyBlepOscillator::square:   return (t < 0.5f ? 1.0f : -1.0f) + blep (t, dt) - blep (std::fmod (t + 0.5f, 1.0f), dt);
            case PolyBlepOscillator::triangle: return t < 0.5f ? 4.0f * t - 1.0f : 3.0f - 4.0f * t;
            default:                           return 2.0f * t - 1.0f - blep (t, dt);
        }
    }

    const char* names[] = { "sine", "square", "triangle", "sawtooth" };

    /** Oscillator already running the given waveform (a waveform change waits for a cycle boundary). */
    PolyBlepOscillator make (int waveform, float hz)
    {
        PolyBlepOscillator osc;
        osc.setWaveform (waveform);
        osc.setFrequency (hz, testSampleRate);
        while (osc.getWaveform() != waveform)
            osc.nextSample();
        return osc;
    }
}

int main()
{
    std::printf ("Pitch\n");
    for (int w = 0; w < 4; ++w)
    {
        auto osc = make (w, 440.0f);
        int crossings = 0;
        float previous = osc.nextSample();
        double sum = 0.0;
        for (int i = 1; i < (int) testSampleRate; ++i)
        {
            const float x = osc.nextSample();
            if (previous < 0.0f && x >= 0.0f)
                ++crossings;
            previous = x;
            sum += x;
        }
        char what[128];
        std::snprintf (what, sizeof (what), "%s at 440 Hz: %d rising zero crossings in 1 s", names[w], crossings);
        check (std::abs (crossings - 440) <= 1, what);
        std::snprintf (what, sizeof (what), "%s has no DC offset (mean %.5f)", names[w], sum / testSampleRate);
        check (std::abs (sum / testSampleRate) < 0.01, what);
    }

    std::printf ("Level\n");
    for (int w = 0; w < 4; ++w)
    {
        // High pitch, where the edge corrections are at their largest. A band-limited square
        // or saw overshoots next to its edges (the Gibbs effect: up to about 1.18 for the
        // ideal square), and at 5 kHz only a few harmonics are left to build the shape, so
        // the range allows both the overshoot and a rounded peak.
        auto osc = make (w, 5000.0f);
        float peak = 0.0f;
        for (int i = 0; i < (int) testSampleRate; ++i)
            peak = std::max (peak, std::abs (osc.nextSample()));
        char what[128];
        std::snprintf (what, sizeof (what), "%s at 5 kHz peaks at %.3f (between 0.7 and 1.25)", names[w], peak);
        check (peak > 0.7f && peak < 1.25f, what);
    }

    std::printf ("Band limiting\n");
    {
        // A naive sawtooth steps by 2 at every wrap; PolyBLEP spreads the step over two samples.
        auto osc = make (PolyBlepOscillator::sawtooth, 2000.0f);
        float previous = osc.nextSample(), largestStep = 0.0f;
        for (int i = 0; i < 4800; ++i)
        {
            const float x = osc.nextSample();
            largestStep = std::max (largestStep, std::abs (x - previous));
            previous = x;
        }
        check (largestStep < 1.9f, "sawtooth step at the wrap is smoothed (largest sample-to-sample step under 1.9)");
    }

    std::printf ("Waveform changes\n");
    {
        // 480 Hz at 48 kHz: exactly 100 samples a cycle. Ask for a sawtooth 30 samples into a square cycle.
        auto osc = make (PolyBlepOscillator::square, 480.0f);
        for (int i = 0; i < 30; ++i)
            osc.nextSample();
        osc.setWaveform (PolyBlepOscillator::sawtooth);

        int squareSamples = 0;
        while (osc.getWaveform() == PolyBlepOscillator::square && squareSamples < 1000)
        {
            osc.nextSample();
            ++squareSamples;
        }
        check (std::abs (squareSamples - 70) <= 1, "a waveform change waits for the end of the current cycle");
        check (osc.getWaveform() == PolyBlepOscillator::sawtooth, "the new waveform takes over at the cycle boundary");
    }

    std::printf ("Pitch change\n");
    {
        auto osc = make (PolyBlepOscillator::sine, 440.0f);
        for (int i = 0; i < 1234; ++i)
            osc.nextSample();
        const float before = osc.nextSample();
        osc.setFrequency (880.0f, testSampleRate);
        const float after = osc.nextSample();
        check (std::abs (after - before) < 0.12f, "a pitch change keeps the phase (no jump in the waveform)");
    }


    std::printf ("Band limiting against the pre-v1.6.0 oscillator\n");
    {
        // A high note at two sample rates. The square and saw use the 4-point residual
        // instead of the 2-point one, and the triangle gets corner residuals where it had none.
        constexpr size_t n = 1 << 15;
        for (const double rate : { 44100.0, 48000.0 })
            for (const float hz : { 2093.0f, 4186.0f })   // C7, C8
                for (const int w : { (int) PolyBlepOscillator::square, (int) PolyBlepOscillator::triangle, (int) PolyBlepOscillator::sawtooth })
                {
                    PolyBlepOscillator osc;
                    osc.setWaveform (w);
                    osc.setFrequency (hz, rate);
                    while (osc.getWaveform() != w)
                        osc.nextSample();
                    float t = 0.0f;
                    const float dt = (float) (hz / rate);
                    std::vector<float> fresh (n), old (n);
                    for (size_t i = 0; i < n; ++i)
                    {
                        fresh[i] = osc.nextSample();
                        old[i] = oldOscillator (w, t, dt);
                        t += dt;
                        if (t >= 1.0f) t -= 1.0f;
                    }
                    const double before = aliasingDb (old, hz, rate), after = aliasingDb (fresh, hz, rate);
                    const double needed = w == PolyBlepOscillator::triangle ? 10.0 : 3.0;
                    char what[200];
                    std::snprintf (what, sizeof (what), "%s at %.0f Hz, %.1f kHz: aliasing %.1f dB, was %.1f dB (at least %.0f dB lower)",
                                   names[w], hz, rate / 1000.0, after, before, needed);
                    check (after <= before - needed, what);
                }
    }

    std::printf ("Harmonic levels\n");
    {
        // The B-spline residual plus its treble compensation must keep the wave's real
        // harmonics close to the ideal sawtooth's (2 / (pi k)) across the audible band.
        const auto amplitude = [] (const std::vector<float>& x, double f)
        {
            double re = 0.0, im = 0.0, weights = 0.0;
            for (size_t i = 0; i < x.size(); ++i)
            {
                const double w = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * (double) i / (double) (x.size() - 1));
                const double a = juce::MathConstants<double>::twoPi * f * (double) i / testSampleRate;
                re += w * x[i] * std::cos (a);
                im -= w * x[i] * std::sin (a);
                weights += w;
            }
            return 2.0 * std::sqrt (re * re + im * im) / weights;
        };
        for (const float hz : { 261.6f, 2093.0f })
        {
            auto osc = make (PolyBlepOscillator::sawtooth, hz);
            std::vector<float> x (1 << 15);
            for (auto& v : x)
                v = osc.nextSample();
            double worst = 0.0;
            for (int k = 1; (double) k * hz <= 12000.0; ++k)
                worst = std::max (worst, std::abs (20.0 * std::log10 (amplitude (x, (float) k * hz) * juce::MathConstants<double>::pi * k / 2.0)));
            char what[160];
            std::snprintf (what, sizeof (what), "sawtooth at %.0f Hz: every harmonic up to 12 kHz within 0.75 dB of ideal (worst %.2f dB)", hz, worst);
            check (worst < 0.75, what);
        }
    }

    std::printf ("Phase-step limit\n");
    {
        for (const int w : { 0, 1, 2, 3 })
        {
            auto osc = make (w, 1000.0f);
            osc.setFrequency (40000.0f, testSampleRate);   // above half the sample rate
            float peak = 0.0f;
            bool finite = true;
            for (int i = 0; i < 48000; ++i)
            {
                const float v = osc.nextSample();
                finite = finite && std::isfinite (v);
                peak = std::max (peak, std::abs (v));
            }
            char what[160];
            std::snprintf (what, sizeof (what), "%s asked for 40 kHz at 48 kHz stays finite and bounded (peak %.3f)", names[w], peak);
            check (finite && peak <= 1.5f, what);
        }
    }

    // ── Random source ───────────────────────────────────────────────────
    const auto randomAt = [] (float hz, juce::uint32 seed)
    {
        RandomStepOscillator r;
        r.reseed (seed);
        r.setFrequency (hz, testSampleRate);
        return r;
    };
    const auto renderRandom = [] (RandomStepOscillator& r, int n)
    {
        std::vector<float> out ((size_t) n);
        for (auto& x : out)
            x = r.nextSample();
        return out;
    };

    std::printf ("Random: repeatability and range\n");
    {
        auto a = randomAt (220.0f, 7), b = randomAt (220.0f, 7), c = randomAt (220.0f, 8);
        const auto x = renderRandom (a, 48000), y = renderRandom (b, 48000), z = renderRandom (c, 48000);
        check (x == y, "the same seed renders bit-identical audio");
        check (x != z, "a different seed renders a different wave");

        for (const float hz : { 55.0f, 1000.0f, 5000.0f, 15000.0f })
        {
            auto r = randomAt (hz, 3);
            float peak = 0.0f;
            for (int i = 0; i < 48000; ++i)
                peak = std::max (peak, std::abs (r.nextSample()));
            char what[128];
            std::snprintf (what, sizeof (what), "at %.0f Hz the output stays within -1..1 (peak %.3f)", hz, peak);
            check (peak <= 1.0f, what);
        }
    }

    std::printf ("Random: step statistics\n");
    {
        // 375 Hz at 48 kHz: exactly 128 samples a cycle, 8 per step.
        auto r = randomAt (375.0f, 11);
        double sum = 0.0, sumSquares = 0.0;
        int count = 0, mostChangedInACycle = 0, cyclesWithAChange = 0;
        auto previous = r.getLevels();
        for (int cycle = 0; cycle < 4000; ++cycle)
        {
            for (int i = 0; i < 128; ++i)
                r.nextSample();
            const auto& levels = r.getLevels();
            int changed = 0;
            for (int k = 0; k < RandomStepOscillator::numSteps; ++k)
            {
                changed += levels[(size_t) k] != previous[(size_t) k] ? 1 : 0;
                sum += levels[(size_t) k];
                sumSquares += (double) levels[(size_t) k] * levels[(size_t) k];
                ++count;
            }
            mostChangedInACycle = std::max (mostChangedInACycle, changed);
            cyclesWithAChange += changed > 0 ? 1 : 0;
            previous = levels;
        }
        const double mean = sum / count, rmsLevel = std::sqrt (sumSquares / count);
        char what[160];
        std::snprintf (what, sizeof (what), "levels are uniform in -1..1 (mean %.3f, RMS %.3f; expected 0 and 0.577)", mean, rmsLevel);
        check (std::abs (mean) < 0.03 && std::abs (rmsLevel - 0.5774) < 0.02, what);
        std::snprintf (what, sizeof (what), "at most one level is replaced per cycle (most seen %d), about 16 of every 17 cycles (%d of 4000)",
                       mostChangedInACycle, cyclesWithAChange);
        check (mostChangedInACycle == 1 && std::abs (cyclesWithAChange - 4000 * 16 / 17) < 20, what);
    }

    std::printf ("Random: pitch\n");
    {
        // 240 Hz: exactly 200 samples a cycle. A pitched wave repeats itself one period later;
        // sample-and-hold noise (every level re-rolled every cycle) would not.
        auto r = randomAt (240.0f, 5);
        const auto x = renderRandom (r, 96000);
        const auto correlation = [&] (int lag)
        {
            double xy = 0.0, xx = 0.0;
            for (size_t i = 0; i + (size_t) lag < x.size(); ++i)
            {
                xy += (double) x[i] * x[i + (size_t) lag];
                xx += (double) x[i] * x[i];
            }
            return xy / xx;
        };
        const double onePeriod = correlation (200), halfStep = correlation (200 + 6);
        char what[160];
        std::snprintf (what, sizeof (what), "the wave repeats one period later (correlation %.2f at 1 period, %.2f off it)", onePeriod, halfStep);
        check (onePeriod > 0.85 && onePeriod > halfStep + 0.3, what);
    }

    std::printf ("Random: band limiting\n");
    {
        // The same stream rendered naively (a level held for each step, hard edges), by tracking
        // the oscillator's phase with the same float steps. The PolyBLEP edges must leave
        // much less energy near Nyquist, where most of the aliasing lands.
        const float hz = 440.25f;
        auto r = randomAt (hz, 9);
        const float inc = (float) (hz / testSampleRate);
        constexpr int n = 8192;
        std::vector<float> smooth ((size_t) n), naive ((size_t) n);
        float phase = 0.0f;
        for (int i = 0; i < n; ++i)
        {
            const int step = std::min ((int) (phase * (float) RandomStepOscillator::numSteps), RandomStepOscillator::numSteps - 1);
            smooth[(size_t) i] = r.nextSample();
            naive[(size_t) i]  = r.getLevels()[(size_t) step];   // the re-rolled level is never the current one
            phase += inc;
            if (phase >= 1.0f)
                phase -= 1.0f;
        }
        const auto bandEnergy = [&] (const std::vector<float>& x, double fromHz, double toHz)
        {
            double total = 0.0;
            for (int k = (int) (fromHz * n / testSampleRate); k < (int) (toHz * n / testSampleRate); ++k)
            {
                double re = 0.0, im = 0.0;
                for (int i = 0; i < n; ++i)
                {
                    const double w = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * i / (n - 1));   // Hann
                    const double angle = juce::MathConstants<double>::twoPi * (double) k * i / n;
                    re += w * x[(size_t) i] * std::cos (angle);
                    im -= w * x[(size_t) i] * std::sin (angle);
                }
                total += re * re + im * im;
            }
            return total;
        };
        const double gain = 10.0 * std::log10 (bandEnergy (naive, 18000.0, 24000.0) / bandEnergy (smooth, 18000.0, 24000.0));
        char what[160];
        std::snprintf (what, sizeof (what), "PolyBLEP edges cut the energy at 18-24 kHz by %.1f dB against hard steps (at least 6 dB)", gain);
        check (gain > 6.0, what);
    }


    // v1.15.0: CUSTOM's tables (dsp/Wavetable.h) on their own, and played by the oscillator.
    // FourierTests checks the presets' shapes and the hand-off; these are the rules of
    // HarmonicSpectrum::sanitise() and WavetableSet::build() that nothing else pins down.
    std::printf ("CUSTOM: the spectrum and the tables\n");
    {
        constexpr float twoPi = juce::MathConstants<float>::twoPi;
        HarmonicSpectrum s;
        s.levels[0] = 1.5f;
        s.levels[1] = -0.25f;
        s.levels[2] = std::numeric_limits<float>::quiet_NaN();
        s.levels[3] = 0.25f;
        s.phases[0] = -0.5f;
        s.phases[1] = 3.5f * twoPi;
        s.phases[2] = std::numeric_limits<float>::infinity();
        s.phases[3] = 1.0f;
        s.sanitise();
        check (s.levels[0] == 1.0f && s.levels[1] == 0.0f && s.levels[2] == 0.0f && s.levels[3] == 0.25f,
               "sanitise: levels clamp to 0..1, a NaN becomes 0, a level in range stays");
        check (std::abs (s.phases[0] - (twoPi - 0.5f)) < 1.0e-5f && std::abs (s.phases[1] - 0.5f * twoPi) < 1.0e-4f
                   && s.phases[2] == 0.0f && s.phases[3] == 1.0f,
               "sanitise: a negative phase wraps up into 0..2 pi, a large one down, infinity becomes 0");
        const auto t0 = s;
        auto t = t0;   // cppcheck (newer than 2.13) reads "t == s" straight after "t = s" as always true
        check (t == s && ! (t != s), "a spectrum equals its copy");   // cppcheck-suppress knownConditionTrueFalse
        t.phases[31] = 0.001f;
        check (t != s, "and differs from it by one phase");

        WavetableSet silent;
        silent.build (HarmonicSpectrum {});
        bool zero = true;
        for (int n = 1; n <= WavetableSet::numTables; ++n)
            for (int i = 0; i < WavetableSet::tableSize + WavetableSet::guardPoints; ++i)
                zero = zero && silent.getTable (n)[i] == 0.0f;
        // (Its scale is left unpinned: build() makes it 1 when the peak is 0, where getScale()'s comment
        // says 4/pi; on silent tables the two are the same.)
        check (zero, "an all-zero spectrum builds silent tables, guard points included");

        // BUILD adds harmonics: the ones already there keep their level (one scale for every table).
        HarmonicSpectrum four, eight;
        for (int k = 1; k <= 8; ++k)
        {
            if (k <= 4)
                four.levels[(size_t) (k - 1)] = 0.5f / (float) k;
            eight.levels[(size_t) (k - 1)] = 0.5f / (float) k;   // the SAW preset's levels: well under maxPeak
        }
        WavetableSet a, b;
        a.build (four);
        b.build (eight);
        bool same = a.getScale() == b.getScale();
        for (int i = 0; i < WavetableSet::tableSize; ++i)
            same = same && a.getTable (4)[i] == b.getTable (4)[i] && a.getTable (32)[i] == a.getTable (4)[i];
        check (same, "adding harmonics 5..8 leaves table 4 (and harmonics 1..4 everywhere) as it was");

        // 32 harmonics at full level, in phase, would peak far above maxPeak: the scale comes down,
        // the same for every table, so table 1 is the fundamental at that scale.
        HarmonicSpectrum loud;
        loud.levels.fill (1.0f);
        loud.phases.fill (0.5f * juce::MathConstants<float>::pi);   // cosines: every harmonic peaks at t = 0
        a.build (loud);
        float peak = 0.0f;
        for (int i = 0; i < WavetableSet::tableSize; ++i)
            peak = std::max (peak, std::abs (a.getTable (32)[i]));
        check (a.getScale() < HarmonicSpectrum::seriesGain && std::abs (peak - (float) WavetableSet::maxPeak) < 1.0e-4f
                   && std::abs (a.getTable (1)[0] - a.getScale()) < 1.0e-6f,
               "a wave that would peak above maxPeak is scaled to peak exactly there, every table by the same scale");
        check (a.getSpectrum() == loud, "the set remembers the spectrum it was built from");

        // A rebuild replaces everything: a sine built over that leaves no other harmonic behind.
        a.build (HarmonicSpectrum::sine());
        double worst = 0.0;
        for (int i = 0; i < WavetableSet::tableSize; ++i)
            worst = std::max (worst, std::abs ((double) a.getTable (32)[i] - std::sin (juce::MathConstants<double>::twoPi * i / WavetableSet::tableSize)));
        check (worst < 1.0e-6 && a.getScale() == HarmonicSpectrum::seriesGain, "rebuilt as a sine, table 32 is sin (2 pi t) and nothing else");

        // Reading: the guard points copy the cycle's first points, so a read across the wrap is smooth.
        b.build (HarmonicSpectrum::saw());
        bool guards = true;
        for (int n : { 1, 7, 32 })
            for (int g = 0; g < WavetableSet::guardPoints; ++g)
                guards = guards && b.getTable (n)[WavetableSet::tableSize + g] == b.getTable (n)[g];
        check (guards, "each table ends with copies of its first three points");
        const float justBefore = b.read (3, 1.0f - 0.25f / (float) WavetableSet::tableSize);
        const float atStart = b.read (3, 0.0f);
        const float justAfter = b.read (3, 0.25f / (float) WavetableSet::tableSize);
        check (std::abs (justBefore - atStart) < 0.01f && std::abs (justAfter - atStart) < 0.01f,
               "table 3 read a quarter point either side of the wrap is within 0.01 of its value there");
        bool samePath = true;
        for (int i = 0; i < 997; ++i)
        {
            const float phase = (float) i / 997.0f;
            samePath = samePath && b.read (9, phase) == WavetableSet::readTable (b.getTable (9), phase);
        }
        check (samePath && b.getTable (0) == b.getTable (1) && b.getTable (99) == b.getTable (32),
               "readTable on getTable (n) is read (n); table numbers outside 1..32 are clamped");

        // The oscillator plays them: a CUSTOM sine at 440 Hz crosses zero 440 times a second and peaks at 1.
        PolyBlepOscillator osc;
        osc.prepare (testSampleRate);
        osc.setWaveform (PolyBlepOscillator::sawtooth);
        osc.setFrequency (440.0f, testSampleRate);
        osc.setCustom (true, 32, &a);
        for (int i = 0; i < 4800; ++i)   // 100 ms: switched at a cycle boundary
            osc.nextSample();
        int crossings = 0;
        float previous = osc.nextSample(), top = 0.0f;
        for (int i = 1; i < (int) testSampleRate; ++i)
        {
            const float x = osc.nextSample();
            crossings += previous < 0.0f && x >= 0.0f ? 1 : 0;
            top = std::max (top, std::abs (x));
            previous = x;
        }
        check (std::abs (crossings - 440) <= 1 && std::abs (top - 1.0f) < 0.01f,
               "the oscillator plays a CUSTOM sine set at its pitch and level (not the sawtooth it is set to)");
    }

    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
