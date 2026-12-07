// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    Unit tests for GrainCloud, the granular source: determinism, density,
    steady level across size and density, pitch, the 32-grain cap, scan,
    retrigger without clicks, and the reference it holds on the sample.

    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target GranularTests
    Run the resulting GranularTests executable; it exits non-zero on failure.
*/
#include <juce_audio_basics/juce_audio_basics.h>
#include "state/SampleData.h"
#include "dsp/GrainCloud.h"
#include <cstdio>
#include <cstring>
#include <cmath>
#include <limits>
#include <random>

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

    std::unique_ptr<SampleData> noiseSample (double seconds)
    {
        juce::AudioBuffer<float> b (1, (int) (seconds * rate));
        std::mt19937 rng (3);
        std::uniform_real_distribution<float> dist (-0.5f, 0.5f);
        for (int i = 0; i < b.getNumSamples(); ++i)
            b.setSample (0, i, dist (rng));
        juce::String error;
        return SampleData::create (b, rate, { "noise", {}, false }, error);
    }

    std::unique_ptr<SampleData> sineSample (double hz, double seconds)
    {
        juce::AudioBuffer<float> b (1, (int) (seconds * rate));
        for (int i = 0; i < b.getNumSamples(); ++i)
            b.setSample (0, i, 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * hz * i / rate));
        juce::String error;
        return SampleData::create (b, rate, { "sine", {}, false }, error);
    }

    GrainCloud::Settings cloud (float sizeMs, float density, float spray = 0.5f, float jitter = 0.0f, float scan = 0.0f)
    {
        GrainCloud::Settings s;
        s.position = 0.5f;
        s.sizeSeconds = sizeMs * 0.001f;
        s.density = density;
        s.spray = spray;
        s.jitterCents = jitter;
        s.scan = scan;
        return s;
    }

    std::vector<float> render (GrainCloud& c, int n)
    {
        std::vector<float> out ((size_t) n);
        for (auto& x : out)
            x = c.nextSample();
        return out;
    }

    double rms (const std::vector<float>& x, size_t from)
    {
        double sum = 0.0;
        for (size_t i = from; i < x.size(); ++i)
            sum += (double) x[i] * x[i];
        return std::sqrt (sum / (double) (x.size() - from));
    }

    double energyAt (const std::vector<float>& x, double hz)
    {
        const double w = juce::MathConstants<double>::twoPi * hz / rate, c = 2.0 * std::cos (w);
        double s1 = 0.0, s2 = 0.0;
        for (const float v : x)
        {
            const double s0 = v + c * s1 - s2;
            s2 = s1;
            s1 = s0;
        }
        return s1 * s1 + s2 * s2 - c * s1 * s2;
    }
}

int main()
{
    char what[200];
    auto noise = noiseSample (2.0);

    std::printf ("Determinism\n");
    {
        GrainCloud a, b, c;
        a.begin (noise.get(), 60, 60, rate, cloud (60, 40, 0.5f, 30.0f, 0.3f), 1234);
        b.begin (noise.get(), 60, 60, rate, cloud (60, 40, 0.5f, 30.0f, 0.3f), 1234);
        c.begin (noise.get(), 60, 60, rate, cloud (60, 40, 0.5f, 30.0f, 0.3f), 999);
        const auto x = render (a, 96000), y = render (b, 96000), z = render (c, 96000);
        check (x == y, "the same seed renders bit-identical audio");
        check (x != z, "a different seed renders different grains");
        a.end(); b.end(); c.end();
    }

    std::printf ("SIMD paths\n");
    {
        // The AVX2, SSE2 and scalar grain loops must render the same audio, bit for bit:
        // they do the same operations in the same order, only on more samples at once.
        const auto renderWith = [&] (GrainCloud::SimdPath path)
        {
            GrainCloud::forceSimdPath (path);
            GrainCloud c;
            c.begin (noise.get(), 64, 60, rate, cloud (73, 80, 0.7f, 40.0f, -0.6f), 2024);
            std::vector<float> out (96000);
            for (size_t i = 0; i < out.size(); i += 333)   // odd block sizes, so every loop's tail is exercised
                c.render (out.data() + i, (int) std::min<size_t> (333, out.size() - i));
            c.end();
            return out;
        };
        const auto scalar    = renderWith (GrainCloud::SimdPath::scalar);
        const auto sse2      = renderWith (GrainCloud::SimdPath::sse2);
        const auto avx2      = renderWith (GrainCloud::SimdPath::avx2);
        const auto avx2Loads = renderWith (GrainCloud::SimdPath::avx2Loads);
        GrainCloud::forceSimdPath (GrainCloud::SimdPath::automatic);

        check (scalar == sse2, "the SSE2 grain loop renders bit-identical audio to the scalar loop");
        std::snprintf (what, sizeof (what), "the AVX2 grain loop renders bit-identical audio to the scalar loop%s",
                       GrainCloud::cpuHasAVX2() ? "" : " (no AVX2 on this CPU: SSE2 was used)");
        check (scalar == avx2, what);
        std::snprintf (what, sizeof (what), "the AVX2 grain loop with scalar loads instead of gather (v1.11.1) is bit-identical too%s",
                       GrainCloud::cpuHasAVX2() ? "" : " (no AVX2 on this CPU: SSE2 was used)");
        check (scalar == avx2Loads, what);
    }

    std::printf ("SIMD paths under pitch modulation (v1.9.0)\n");
    {
        // The pitch ratio scales each grain's step once per render() call, before the
        // grain loop, so the paths must still agree bit for bit: first at a steady 1.37,
        // then with the ratio changing between calls (grains started at one ratio follow another).
        const auto renderWith = [&] (GrainCloud::SimdPath path, bool changing)
        {
            GrainCloud::forceSimdPath (path);
            GrainCloud c;
            c.begin (noise.get(), 64, 60, rate, cloud (73, 80, 0.7f, 40.0f, -0.6f), 2024);
            std::vector<float> out (96000);
            int call = 0;
            for (size_t i = 0; i < out.size(); i += 29, ++call)   // odd chunks, as the voice's 32-sample ones
            {
                c.setPitchRatio (changing ? 1.37f * (float) std::pow (2.0, std::sin (0.05 * call) / 12.0) : 1.37f);
                c.render (out.data() + i, (int) std::min<size_t> (29, out.size() - i));
            }
            c.end();
            return out;
        };
        for (const bool changing : { false, true })
        {
            const auto scalar    = renderWith (GrainCloud::SimdPath::scalar, changing);
            const auto sse2      = renderWith (GrainCloud::SimdPath::sse2, changing);
            const auto avx2      = renderWith (GrainCloud::SimdPath::avx2, changing);
            const auto avx2Loads = renderWith (GrainCloud::SimdPath::avx2Loads, changing);
            std::snprintf (what, sizeof (what), "pitch ratio %s: SSE2 and AVX2 (gather and loads) grain loops are bit-identical to the scalar loop%s",
                           changing ? "moving around 1.37" : "1.37",
                           GrainCloud::cpuHasAVX2() ? "" : " (no AVX2 on this CPU: SSE2 was used)");
            check (scalar == sse2 && scalar == avx2 && scalar == avx2Loads, what);
        }
        GrainCloud::forceSimdPath (GrainCloud::SimdPath::automatic);

        // A grain sized to fit the file at its starting pitch, then bent up two octaves,
        // must not read past the end of its copy: it ends there instead (v1.11.1).
        GrainCloud g;
        g.begin (noise.get(), 60, 60, rate, cloud (500, 20, 1.0f), 77);
        bool finite = true;
        for (int i = 0; i < 96000; i += 32)
        {
            g.setPitchRatio (i < 4800 ? 1.0f : 4.0f);
            float x[32];
            g.render (x, 32);
            for (const float v : x)
                finite = finite && std::isfinite (v) && std::abs (v) < 10.0f;
        }
        check (finite, "grains bent two octaves up after they started stay inside the sample (bounded output)");
        g.end();
    }

    std::printf ("Bent past the end of the sample (v1.11.1)\n");
    {
        // One grain of 100 ms at the end of a 0.25 s file (Position at the end, no spray, one grain a
        // second), bent up two octaves after 1024 samples: it would need four times the file
        // it has left. It must end at the end of the file, on the same sample and with the same
        // audio whatever the block size (until v1.11.0 its step shrank to fit each block, so the
        // block size changed the sound), and on every SIMD path.
        auto shortNoise = noiseSample (0.25);
        constexpr int bendAt = 1024, total = 4096;   // the grain's own length is 4800 samples
        const auto renderBent = [&] (int blockSize, GrainCloud::SimdPath path, bool& ended)
        {
            GrainCloud::forceSimdPath (path);
            GrainCloud g;
            auto atTheEnd = cloud (100, 1, 0.0f);
            atTheEnd.position = 0.999f;   // 1 would wrap round to the start; this is clamped to the last start that fits
            g.begin (shortNoise.get(), 60, 60, rate, atTheEnd, 31);
            std::vector<float> out ((size_t) total);
            for (int i = 0; i < total; i += blockSize)
            {
                if (i == bendAt)
                {
                    g.stopSpawning();   // just the one grain
                    g.setPitchRatio (4.0f);
                }
                g.render (out.data() + i, blockSize);
            }
            ended = ! g.isSounding() && g.getNumActiveGrains() == 0;
            g.end();
            return out;
        };

        bool ended = false;
        const auto reference = renderBent (32, GrainCloud::SimdPath::scalar, ended);
        bool allEnded = ended, allSame = true;
        for (const auto path : { GrainCloud::SimdPath::scalar, GrainCloud::SimdPath::sse2,
                                 GrainCloud::SimdPath::avx2, GrainCloud::SimdPath::avx2Loads })
            for (const int blockSize : { 32, 128, 512, 1024 })
            {
                allSame = allSame && renderBent (blockSize, path, ended) == reference;
                allEnded = allEnded && ended;
            }
        GrainCloud::forceSimdPath (GrainCloud::SimdPath::automatic);

        int last = -1;   // the last sample the grain sounded on
        for (int i = 0; i < total; ++i)
            if (reference[(size_t) i] != 0.0f)
                last = i;
        // 0.25 s file, grain starts at 12000 - 4800 - 3; 1024 samples later 3779 samples of file are
        // left, which four times the speed reads in about 945 samples.
        std::snprintf (what, sizeof (what), "it sounds until the end of the file, then stops (last sound at sample %d, expected about %d)",
                       last, bendAt + 945);
        check (std::abs (last - (bendAt + 945)) <= 2, what);
        check (allEnded, "the grain has ended (not frozen in place) well before its 4800 samples are up");
        check (allSame, "the same audio for blocks of 32, 128, 512 and 1024 samples, on every SIMD path");
    }

    std::printf ("Odd inputs (v1.11.1)\n");
    {
        GrainCloud g;
        g.begin (noise.get(), 60, 60, rate, cloud (60, 40), 5);
        const auto expected = render (g, 4800);
        g.end();

        g.begin (noise.get(), 60, 60, rate, cloud (60, 40), 5);
        float untouched[4] = { 7.0f, 7.0f, 7.0f, 7.0f };
        g.render (untouched, 0);
        g.render (untouched, -3);
        g.setPitchRatio (std::numeric_limits<float>::quiet_NaN());
        g.setPitchRatio (std::numeric_limits<float>::infinity());
        auto broken = g.getSettings();
        broken.position = std::numeric_limits<float>::quiet_NaN();
        broken.scan = std::numeric_limits<float>::infinity();
        broken.sizeSeconds = -std::numeric_limits<float>::infinity();
        broken.density = std::numeric_limits<float>::quiet_NaN();
        broken.spray = std::numeric_limits<float>::quiet_NaN();
        broken.jitterCents = std::numeric_limits<float>::quiet_NaN();
        g.setSettings (broken);
        const auto got = render (g, 4800);
        check (untouched[0] == 7.0f && untouched[3] == 7.0f, "render() with no samples (or a negative count) writes nothing");
        check (got == expected, "a NaN or infinite pitch ratio or setting is ignored: the cloud renders exactly as without it");
        // cppcheck-suppress knownConditionTrueFalse ; cppcheck reads the guard too: that it holds is the test
        check (g.getGrainPositions (nullptr, 8) == 0, "getGrainPositions() with no destination returns 0");
        g.end();

        check (! g.begin (noise.get(), 60, 60, std::numeric_limits<double>::quiet_NaN(), cloud (60, 40), 5) && ! g.isActive()
                 && noise->users.load() == 0,
               "begin() refuses a NaN sample rate and holds no reference");
    }

    std::printf ("Density\n");
    for (const float density : { 5.0f, 50.0f, 200.0f })
    {
        GrainCloud g;
        g.begin (noise.get(), 60, 60, rate, cloud (5, density), 42);
        render (g, 480000);   // 10 s
        const auto expected = (double) density * 10.0;
        std::snprintf (what, sizeof (what), "%.0f grains/s for 10 s starts %lld grains (expected %.0f +-5%%)", density, (long long) g.getGrainsStarted(), expected);
        check (std::abs ((double) g.getGrainsStarted() - expected) <= 0.05 * expected + 1.0, what);
        g.end();
    }

    std::printf ("Level\n");
    {
        double lowest = 1e9, highest = 0.0;
        for (const float size : { 30.0f, 100.0f, 300.0f })
            for (const float density : { 10.0f, 40.0f, 100.0f })
            {
                if (size * 0.001f * density < 1.0f)
                    continue;   // thinner clouds have gaps between grains: quieter by design
                GrainCloud g;
                g.begin (noise.get(), 60, 60, rate, cloud (size, density, 1.0f), 7);
                const auto out = render (g, 192000);
                const double level = rms (out, 48000);   // after the cloud has filled up
                lowest = std::min (lowest, level);
                highest = std::max (highest, level);
                g.end();
            }
        const double spread = juce::Decibels::gainToDecibels (highest / lowest);
        std::snprintf (what, sizeof (what), "the level stays within +-3 dB from 30 to 300 ms and 10 to 100 grains/s (spread %.1f dB)", spread);
        check (spread < 6.0, what);
    }

    std::printf ("Pitch\n");
    {
        auto sine = sineSample (440.0, 2.0);
        for (const int note : { 60, 72 })
        {
            GrainCloud g;
            g.begin (sine.get(), note, 60, rate, cloud (80, 30, 0.3f), 11);
            const auto out = render (g, 96000);
            const double expected = 440.0 * std::pow (2.0, (note - 60) / 12.0);
            const double onPitch = energyAt (out, expected), off = energyAt (out, expected * 1.12);
            std::snprintf (what, sizeof (what), "grains of a 440 Hz sample at +%d semitones sound at %.0f Hz (%.0f dB above a nearby frequency)",
                           note - 60, expected, 10.0 * std::log10 (onPitch / off));
            check (onPitch > 100.0 * off, what);
            g.end();
        }
    }

    std::printf ("Grain cap\n");
    {
        GrainCloud g;
        g.begin (noise.get(), 60, 60, rate, cloud (500, 200), 5);   // wants 100 grains at once
        int most = 0;
        for (int i = 0; i < 96000; ++i)
        {
            g.nextSample();
            most = std::max (most, g.getNumActiveGrains());
        }
        std::snprintf (what, sizeof (what), "never more than %d grains at once (most seen %d); further onsets are skipped", GrainCloud::maxGrains, most);
        check (most == GrainCloud::maxGrains, what);
        g.end();
    }

    std::printf ("Scan\n");
    {
        // Spray 0: every grain starts at the scan head. With Scan +1 the head moves at the file's
        // own speed, so the grains' positions move by about 1 s of file per second.
        // The cloud's position: render on until a grain is sounding, then read it.
        const auto cloudPosition = [] (GrainCloud& c)
        {
            float p[GrainCloud::maxGrains];
            for (int i = 0; i < 48000; ++i)
            {
                if (c.getGrainPositions (p, 1) == 1)
                    return p[0];
                c.nextSample();
            }
            return -1.0f;
        };

        GrainCloud g;
        g.begin (noise.get(), 60, 60, rate, cloud (20, 50, 0.0f, 0.0f, 1.0f), 9);
        render (g, 4800);
        const float before = cloudPosition (g);
        render (g, 24000);   // 0.5 s: a quarter of the 2 s file
        const float moved = cloudPosition (g) - before;
        std::snprintf (what, sizeof (what), "Scan +1 moves the cloud through a 2 s file at its own speed (0.5 s moved it %.3f of the file, expected 0.25)", moved);
        check (std::abs (moved - 0.25f) < 0.03f, what);
        g.end();

        g.begin (noise.get(), 60, 60, rate, cloud (20, 50, 0.0f, 0.0f, 0.0f), 9);
        render (g, 4800);
        const float frozen = cloudPosition (g);
        render (g, 48000);
        const float later = cloudPosition (g);
        std::snprintf (what, sizeof (what), "Scan 0 freezes the cloud in place (%.3f, then %.3f a second later)", frozen, later);
        check (frozen >= 0.0f && std::abs (later - frozen) < 0.02f, what);
        g.end();
    }

    std::printf ("Retrigger and references\n");
    {
        GrainCloud g;
        g.begin (noise.get(), 60, 60, rate, cloud (100, 40), 1);
        render (g, 24000);
        const int sounding = g.getNumActiveGrains();
        g.begin (noise.get(), 67, 60, rate, cloud (100, 40), 2);   // retrigger at another pitch
        check (sounding > 0 && g.getNumActiveGrains() == sounding, "a retrigger keeps the sounding grains (they fade out by their window: no click)");
        check (noise->users.load() == 1, "one reference on the sample while the cloud plays");

        g.stopSpawning();
        int n = 0;
        while (g.isSounding() && n < 96000) { g.nextSample(); ++n; }
        check (! g.isSounding() && n <= 4800 + 2, "after stopSpawning() the last grains end within one grain length");
        g.end();
        g.end();
        check (noise->users.load() == 0, "end() releases the sample, and calling it twice is harmless");
        check (! g.begin (nullptr, 60, 60, rate, cloud (80, 30), 1) && ! g.isActive(), "no sample: begin() refuses and plays nothing");
    }

    std::printf ("\nv1.12.0 fixes: the copy follows Jitter (7b), Size and Density glide (7c)\n");
    {
        // 7b. The note sits 2.5 semitones up (below the 3-semitone limit of the full-rate copy);
        // Jitter of 100 cents pushes some grains past it. Each must then read the half-rate copy,
        // so no grain steps faster than SampleReader::maxFullRateIncrement.
        auto twoSeconds = noiseSample (2.0);
        GrainCloud g;
        g.begin (twoSeconds.get(), 62, 60, rate, cloud (50, 200, 0.5f, 100.0f), 17);
        g.setPitchRatio ((float) std::pow (2.0, 0.5 / 12.0));
        double highest = 0.0;
        for (int i = 0; i < 48000; ++i)
        {
            g.nextSample();
            highest = std::max (highest, g.getHighestGrainStep());
        }
        std::printf ("    highest grain step: %.4f (limit %.4f)\n", highest, SampleReader::maxFullRateIncrement);
        check (highest <= SampleReader::maxFullRateIncrement + 1.0e-9, "7b: a grain jittered past the limit reads the next band-limited copy");
        g.end();

        // 7c. Two identical clouds; one has Density jumped from 10 to 200 (overlap gain 1 to 0.25).
        // Right after the change the grains are still the same in both, so the ratio of the two
        // outputs is the gain change: it must start near 1 and glide, not drop to 0.25 at once.
        GrainCloud a, b;
        a.begin (twoSeconds.get(), 60, 60, rate, cloud (80, 10), 99);
        b.begin (twoSeconds.get(), 60, 60, rate, cloud (80, 10), 99);
        for (int i = 0; i < 4800; ++i) { a.nextSample(); b.nextSample(); }
        a.setSettings (cloud (80, 200));
        double firstRatio = 0.0, laterRatio = 0.0;
        for (int i = 0; i < 480; ++i)
        {
            const float x = a.nextSample(), y = b.nextSample();
            if (std::abs (y) > 0.01f)
            {
                if (firstRatio == 0.0)
                    firstRatio = (double) x / (double) y;
                laterRatio = (double) x / (double) y;
            }
        }
        std::printf ("    gain ratio just after the change: %.4f, 10 ms later: %.4f\n", firstRatio, laterRatio);
        check (firstRatio > 0.98 && firstRatio <= 1.0, "7c: Density's change does not step the level");
        check (laterRatio < firstRatio && laterRatio > 0.25, "7c: the level glides towards the new overlap");
        a.end();
        b.end();
    }

    std::printf ("\nv1.16.5 Movement: SIZE SPREAD, PAN SPREAD, FREEZE, SCAN SYNC\n");
    {
        // The scenario of v1.16.2 below, rendered by v1.16.2's GrainCloud.h (git 2148349) with its
        // private generator read out: its state and an FNV-1a hash of the audio after 10 s.
        constexpr juce::uint32 v1162State = 0x46847ef0u;
        constexpr juce::uint64 v1162Hash = 0x02b7a9ba4ffcbde1ull;
        const auto tenSeconds = [&] (const GrainCloud::Settings& s, juce::uint64& hash)
        {
            GrainCloud g;
            g.begin (noise.get(), 64, 60, rate, s, 12345);
            std::vector<float> out (512);
            hash = 1469598103934665603ull;
            for (int n = 0; n < (int) (10.0 * rate); n += 512)
            {
                g.render (out.data(), 512);
                for (const float x : out)
                {
                    juce::uint32 bits;
                    std::memcpy (&bits, &x, sizeof (bits));
                    hash = (hash ^ bits) * 1099511628211ull;
                }
            }
            const auto state = g.getRandomState();
            g.end();
            return state;
        };
        GrainCloud::Settings s;
        s.position = 0.3f; s.scan = 0.4f; s.sizeSeconds = 0.08f; s.density = 60.0f; s.spray = 0.5f; s.jitterCents = 30.0f;
        juce::uint64 hash = 0;
        const auto state = tenSeconds (s, hash);
        std::snprintf (what, sizeof (what), "spreads at 0: the generator's state after 10 s is v1.16.2's (0x%08x), and so is the audio", (unsigned) state);
       #if JUCE_MSVC
        // The hash was taken from a GCC / Clang build; MSVC rounds the float arithmetic its own
        // way, so its audio differs bit for bit from those builds (as v1.16.2's did). The Windows
        // job's compare test checks its audio against v1.16.2 built by the same compiler.
        juce::ignoreUnused (v1162Hash);
        check (state == v1162State, what);
       #else
        check (state == v1162State && hash == v1162Hash, what);
       #endif
        s.sizeSpread = 0.3f;
        juce::uint64 spreadHash = 0;
        check (tenSeconds (s, spreadHash) != v1162State, "SIZE SPREAD above 0 draws from the generator (the test can see a draw)");
        s.sizeSpread = 0.0f;
        s.panSpread = 0.3f;
        check (tenSeconds (s, spreadHash) != v1162State, "PAN SPREAD above 0 draws from the generator");
    }
    {
        // SIZE SPREAD: each grain's length within SIZE x (1 +- spread), and the spread used.
        GrainCloud g;
        auto s = cloud (100, 80);
        s.sizeSpread = 0.4f;
        g.begin (noise.get(), 60, 60, rate, s, 21);
        float pans[GrainCloud::maxGrains], sizes[GrainCloud::maxGrains];
        float shortest = 1.0f, longest = 0.0f;
        for (int block = 0; block < 400; ++block)
        {
            render (g, 240);
            const int n = g.getGrainPansAndSizes (pans, sizes, GrainCloud::maxGrains);
            for (int i = 0; i < n; ++i)
            {
                shortest = std::min (shortest, sizes[i]);
                longest  = std::max (longest,  sizes[i]);
            }
        }
        std::snprintf (what, sizeof (what), "SIZE 100 ms, SIZE SPREAD 40%%: every grain 60..140 ms (%.1f to %.1f ms), the range used", shortest * 1000.0f, longest * 1000.0f);
        check (shortest >= 0.060f - 1.0f / (float) rate && longest <= 0.140f + 1.0f / (float) rate && shortest < 0.07f && longest > 0.13f, what);
        g.end();
    }
    {
        // PAN SPREAD: constant power. Each grain's gains satisfy L^2 + R^2 = 2 wherever it lands,
        // so an uncorrelated cloud (noise, Spray 100%) keeps its level: (L^2 + R^2) / 2 of the
        // stereo cloud against the mono cloud's x^2, over 10 s, at the centre and off it.
        const auto power = [&] (float panSpread, float voicePan)
        {
            GrainCloud g;
            auto s = cloud (60, 60, 1.0f);
            s.panSpread = panSpread;
            g.begin (noise.get(), 60, 60, rate, s, 33);
            g.setVoicePan (voicePan);
            std::vector<float> mid (480), side (480);
            double sum = 0.0;
            const int blocks = (int) (10.0 * rate) / 480;
            for (int b = 0; b < blocks; ++b)
            {
                g.render (mid.data(), panSpread > 0.0f ? side.data() : nullptr, 480);
                for (int i = 0; i < 480; ++i)
                {
                    if (panSpread > 0.0f)
                    {
                        const double l = (double) mid[(size_t) i] + side[(size_t) i], r = (double) mid[(size_t) i] - side[(size_t) i];
                        sum += 0.5 * (l * l + r * r);
                    }
                    else
                    {
                        const auto lr = GrainMovement::panGains (voicePan);   // the voice's own pan of the mono cloud
                        const double l = (double) mid[(size_t) i] * (double) lr.left, r = (double) mid[(size_t) i] * (double) lr.right;
                        sum += 0.5 * (l * l + r * r);
                    }
                }
            }
            g.end();
            return 10.0 * std::log10 (std::max (sum, 1.0e-30));
        };
        double worst = 0.0;
        for (const float voicePan : { 0.0f, 0.5f })
        {
            const double reference = power (0.0f, voicePan);
            for (const float spread : { 0.1f, 0.5f, 1.0f })
                worst = std::max (worst, std::abs (power (spread, voicePan) - reference));
        }
        std::snprintf (what, sizeof (what), "PAN SPREAD 10..100%% keeps the cloud's level within 0.5 dB, at the centre and at pan 0.5 (worst %.2f dB)", worst);
        check (worst < 0.5, what);

        // Spread 0 with a side buffer: every grain at the voice's place, the side is the pan's.
        GrainCloud g;
        g.begin (noise.get(), 60, 60, rate, cloud (60, 60), 33);
        g.setVoicePan (0.0f);
        std::vector<float> mid (480), side (480, 1.0f);
        g.render (mid.data(), side.data(), 480);
        bool silentSide = true;
        for (const float x : side)
            silentSide = silentSide && x == 0.0f;
        check (silentSide && ! g.needsStereo(), "PAN SPREAD 0 at the centre: no side signal, and the cloud asks for no stereo path");
        g.end();
    }
    {
        // FREEZE: the head holds while SCAN runs; POSITION moves it; letting go resumes from there.
        GrainCloud g;
        auto s = cloud (40, 20, 0.0f, 0.0f, 1.0f);
        g.begin (noise.get(), 60, 60, rate, s, 5);
        render (g, 9600);
        s.freeze = true;
        g.setSettings (s);
        const float held = g.getHeadPosition();
        render (g, 48000);
        const float stillHeld = g.getHeadPosition();
        s.position = 0.7f;   // +0.2
        g.setSettings (s);
        const float scrubbed = g.getHeadPosition();
        render (g, 4800);
        const float scrubbedLater = g.getHeadPosition();
        s.freeze = false;
        g.setSettings (s);
        render (g, 4800);   // 0.1 s at the file's own speed: 0.05 of a 2 s file
        const float resumed = g.getHeadPosition();
        std::snprintf (what, sizeof (what), "FREEZE holds the head (%.4f, %.4f a second later); POS +0.2 moves it to %.4f; release resumes from there (%.4f after 0.1 s)",
                       held, stillHeld, scrubbed, resumed);
        const float expectScrub = held + 0.2f - std::floor (held + 0.2f);
        check (held == stillHeld && std::abs (scrubbed - expectScrub) < 1.0e-5f && scrubbed == scrubbedLater
                 && std::abs (resumed - scrubbed - 0.05f) < 1.0e-3f, what);
        g.end();
    }
    {
        // SCAN SYNC: the head crosses the whole sample in exactly one division at the tempo,
        // both ways, free-running (no host playing). Measured between two wraps of the offset.
        double worstMs = 0.0;
        bool allFound = true;
        for (const double bpm : { 60.0, 97.0, 120.0, 180.0 })
            for (const float scan : { 0.5f, -0.5f, 1.2f, -2.0f, 0.1f })
            {
                GrainCloud g;
                auto s = cloud (20, 5, 0.0f, 0.0f, scan);
                s.scanSync = true;
                g.begin (noise.get(), 60, 60, rate, s, 7);
                g.setClock ({ false, 0.0, bpm, 4.0 });
                const double expected = GrainMovement::crossingSeconds (GrainMovement::syncDivision (scan), bpm, 4.0) * rate;
                std::vector<float> out (64);
                double last = g.getScanOffset();
                long long wraps[2] = { -1, -1 };
                int found = 0;
                const long long limit = (long long) (expected * 2.5) + 1000;
                for (long long n = 0; n < limit && found < 2; ++n)
                {
                    g.nextSample();
                    const double now = g.getScanOffset();
                    if (scan > 0.0f ? now < last : now > last)
                        wraps[found++] = n;
                    last = now;
                }
                g.end();
                if (found < 2) { allFound = false; continue; }
                // Forward the first wrap is a full crossing from 0; backward it is the first step below 0.
                const double measured = scan > 0.0f ? (double) wraps[0] + 1.0 : (double) (wraps[1] - wraps[0]);
                worstMs = std::max (worstMs, std::abs (measured - expected) / rate * 1000.0);
            }
        std::snprintf (what, sizeof (what), "SCAN SYNC: the head crosses the sample in one division within 1 ms at 60..180 BPM, both ways (worst %.3f ms)", worstMs);
        check (allFound && worstMs <= 1.0, what);

        // With a host playing: back to POSITION on the bar line (1/4 at 120 BPM, started mid-bar).
        GrainCloud g;
        auto s = cloud (20, 5, 0.0f, 0.0f, 1.0f);   // 1.0 -> 1/4 (band 4 of 9)
        s.scanSync = true;
        g.begin (noise.get(), 60, 60, rate, s, 7);
        const double beatsPerSample = 120.0 / 60.0 / rate;
        double ppq = 2.25;   // the bar line comes at beat 4, 1.75 beats (0.875 s) in
        std::vector<float> out (256);
        double beforeBar = 0.0, afterBar = 1.0;
        for (int b = 0; b < 400; ++b)
        {
            g.setClock ({ true, ppq, 120.0, 4.0 });
            g.setBlockSample (0);
            const bool crosses = ppq < 4.0 && ppq + 256 * beatsPerSample >= 4.0;
            if (crosses)
            {
                const int at = (int) std::ceil ((4.0 - ppq) / beatsPerSample);
                g.render (out.data(), at);
                beforeBar = g.getScanOffset();
                g.setBlockSample (at);
                g.render (out.data(), 1);
                afterBar = g.getScanOffset();
                g.setBlockSample (at + 1);
                g.render (out.data(), 256 - at - 1);
            }
            else
            {
                g.render (out.data(), 256);
            }
            ppq += 256 * beatsPerSample;
        }
        std::snprintf (what, sizeof (what), "SCAN SYNC with a host: the head restarts at POSITION on the bar line (offset %.4f just before, %.6f just after)", beforeBar, afterBar);
        check (beforeBar > 0.7 && afterBar < 2.0 / (0.5 * rate), what);
        g.end();

        // After a change of time signature the restarts follow the host's bar lines, as the LFO's
        // bars do: 4/4 for two bars, then 3/4 from beat 8, so the bars start at 8, 11, 14, 17 and 20
        // (counted from beat 0 they would fall on 9, 12, 15 and 18).
        {
            GrainMovement::BarRestarts restarts;
            const double perSample = 120.0 / 60.0 / rate;
            double song = 8.3;
            int restartCount = 0;
            double worstBeats = 0.0;
            for (int b = 0; b < 1200; ++b)
            {
                GrainCloud::Clock c;
                c.hostPlaying = true;
                c.ppq = song;
                c.bpm = 120.0;
                c.beatsPerBar = 3.0;
                c.hasBarStart = true;
                c.barStartPpq = 8.0 + 3.0 * std::floor ((song - 8.0) / 3.0);
                bool now = false;
                const int at = restarts.next (c, 1.0f, 0, rate, 256, now);   // 1.0 -> 1/4: a restart every bar
                const auto record = [&] (double where)
                {
                    ++restartCount;
                    const double fromBar = where - 8.0 - 3.0 * std::round ((where - 8.0) / 3.0);
                    worstBeats = std::max (worstBeats, std::abs (fromBar));
                };
                if (now)
                    record (song);
                if (at > 0)
                {
                    record (song + (double) at * perSample);
                    restarts.passed();
                }
                song += 256 * perSample;
            }
            std::snprintf (what, sizeof (what), "SCAN SYNC after 4/4 then 3/4: the head restarts on the host's bar lines (%d restarts, worst %.6f beats off)",
                           restartCount, worstBeats);
            check (restartCount == 4 && worstBeats <= perSample, what);
        }

        check (GrainMovement::syncDivision (0.01f) == Lfo::Division::bars4 && GrainMovement::syncDivision (-2.0f) == Lfo::Division::sixteenthTriplet
                 && GrainMovement::syncDivision (1.0f) == Lfo::Division::quarter,
               "SCAN's size picks the divisions from 4 bars (just off 0) to 1/16T (the ends), 1/4 at +-1");
    }

    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
