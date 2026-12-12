// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    Tests for CHARACTER, the Volterra stage (dsp/Volterra.h, v1.13.0):
      - the six kernel sets are VolterraFilter's, in its order, and the stage's sum matches a
        plain double-precision sum within 1e-5;
      - a sine's harmonics grow with level as x|x| and x^3 predict (and only odd ones appear);
      - a 5 kHz sine at full level aliases below -80 dB, and an 8011 Hz sine below -80 dB at
        -6 dBFS and below -75 dB at 0 dBFS;
      - a minute of loud noise gives no NaN and no DC;
      - the latency is 60 samples, the dry path is delayed to match, and the processor reports it
        only while MIX is above 0;
      - MIX 0 renders exactly what it did without the stage, and CHARACTER changes do not click.
    It also prints, for the manual, what each kernel set does to a 220 Hz sine at -6 and -18 dBFS
    and to the level at a few frequencies.

    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target VolterraTests
    Run the resulting VolterraTests executable; it exits non-zero on failure.
*/
#include "plugin/NeonSynthProcessor.h"
#include "dsp/Volterra.h"
#include <array>
#include <cmath>
#include <complex>
#include <functional>
#include <cstdio>
#include <memory>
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
    constexpr double twoPi = juce::MathConstants<double>::twoPi;

    /** A stage at 48 kHz with MIX at `mix` and settled there (no glide), playing `character`. */
    std::unique_ptr<VolterraStage> makeStage (int character, float mix)
    {
        auto stage = std::make_unique<VolterraStage>();
        stage->setCharacter (character);
        stage->setMix (mix);
        stage->prepare (rate);
        return stage;
    }

    /** Runs a mono signal through the stage, in blocks of 512. */
    std::vector<float> run (VolterraStage& stage, std::vector<float> x)
    {
        for (size_t start = 0; start < x.size(); start += 512)
        {
            float* channel = x.data() + start;
            stage.process (&channel, 1, (int) std::min<size_t> (512, x.size() - start));
        }
        return x;
    }

    std::vector<float> sine (double hz, size_t n, double amplitude)
    {
        std::vector<float> x (n);
        for (size_t i = 0; i < n; ++i)
            x[i] = (float) (amplitude * std::sin (twoPi * hz * (double) i / rate));
        return x;
    }

    /** The amplitude of `hz` in x[from .. from + length), which must hold whole cycles of it. */
    double amplitudeAt (const std::vector<float>& x, size_t from, size_t length, double hz)
    {
        std::complex<double> sum;
        for (size_t i = 0; i < length; ++i)
            sum += (double) x[from + i] * std::polar (1.0, -twoPi * hz * (double) i / rate);
        return 2.0 * std::abs (sum) / (double) length;
    }

    double dB (double ratio)   { return 20.0 * std::log10 (std::max (ratio, 1.0e-12)); }

    /** The pruned Volterra sum, straight from its definition, in double. */
    std::vector<double> reference (const VolterraKernels& k, const std::vector<float>& x)
    {
        std::vector<double> y (x.size());
        for (size_t n = 0; n < x.size(); ++n)
        {
            double sum = 0.0;
            for (size_t i = 0; i < (size_t) VolterraKernels::memory && i <= n; ++i)
            {
                const double v = (double) x[n - i];
                sum += (double) k.h1[i] * v + (double) k.h2[i] * v * std::abs (v) + (double) k.h3[i] * v * v * v;
            }
            y[n] = sum;
        }
        return y;
    }

    void setParameter (NeonSynthProcessor& p, const juce::String& id, float value)
    {
        auto* param = p.getAPVTS().getParameter (id);
        param->setValueNotifyingHost (param->convertTo0to1 (value));
    }

    /** Renders `blocks` blocks of 512 with a C major chord held, after `configure`; both channels, one after the other. */
    std::vector<float> renderProcessor (const std::function<void (NeonSynthProcessor&)>& configure, int blocks)
    {
        auto processor = std::make_unique<NeonSynthProcessor>();
        configure (*processor);
        processor->setRateAndBufferSizeDetails (rate, 512);
        processor->prepareToPlay (rate, 512);
        juce::AudioBuffer<float> buffer (2, 512);
        std::vector<float> out;
        for (int b = 0; b < blocks; ++b)
        {
            juce::MidiBuffer midi;
            if (b == 0)
                for (const int note : { 48, 60, 64, 67 })
                    midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 120), 0);
            processor->processBlock (buffer, midi);
            for (int ch = 0; ch < 2; ++ch)
                out.insert (out.end(), buffer.getReadPointer (ch), buffer.getReadPointer (ch) + 512);
        }
        return out;
    }
}

// cppcheck-suppress constParameter ; main's signature is fixed by the language
int main()
{
    juce::ScopedJuceInitialiser_GUI juce;   // the processor's timer needs the message manager

    std::printf ("The kernel sets\n");
    {
        static_assert (VolterraCharacters::count == 6, "CHARACTER has six choices, final once shipped");
        check (juce::String (VolterraCharacters::names[0]) == "Analog Warmth" && juce::String (VolterraCharacters::names[1]) == "Tape Slap"
                   && juce::String (VolterraCharacters::names[2]) == "Glass Harmonic" && juce::String (VolterraCharacters::names[3]) == "Metallic Klang"
                   && juce::String (VolterraCharacters::names[4]) == "Sub Octave" && juce::String (VolterraCharacters::names[5]) == "Bitecrusher",
               "six names, in VolterraFilter's order");

        // Spot values from VolterraPresets.h, worked out by hand from its recurrences.
        const auto warmth = VolterraCharacters::build (0), glass = VolterraCharacters::build (2), klang = VolterraCharacters::build (3);
        check (warmth.h1[0] == 1.0f && warmth.h2[0] == 0.04f && warmth.h3[0] == -0.025f && std::abs (warmth.h1[1] - 0.88f) < 1e-7f,
               "Analog Warmth starts 1, 0.04, -0.025 and decays by 0.88 in h1");
        check (glass.h1[0] == 0.70f && glass.h1[1] == 0.0f && glass.h1[7] == 0.0f && std::abs (glass.h1[8] - 0.70f * 0.82f) < 1e-7f,
               "Glass Harmonic's h1 is a comb: a tap every 8, each 0.82 of the last");
        check (klang.h1[1] < 0.0f && std::abs (klang.h2[1] + 0.5f * 0.06f * 0.88f) < 1e-7f && std::abs (klang.h3[1] + 0.7f * 0.04f * 0.86f) < 1e-7f,
               "Metallic Klang's signs alternate (h2: 1, -0.5, 0.25; h3: 1, -0.7)");

        for (int c = 0; c < VolterraCharacters::count; ++c)
        {
            const auto raw = VolterraCharacters::build (c);
            const auto& played = VolterraCharacters::table()[(size_t) c];
            double sum = 0.0, worstScale = 0.0;
            const double scale = VolterraCharacters::levelScale (raw);
            for (size_t m = 0; m < (size_t) VolterraKernels::memory; ++m)
            {
                sum += (double) played.h1[m];
                worstScale = std::max ({ worstScale, std::abs ((double) played.h2[m] - scale * (double) raw.h2[m]),
                                         std::abs ((double) played.h3[m] - scale * (double) raw.h3[m]) });
            }
            check (std::abs (sum - 1.0) < 1e-5 && worstScale < 1e-7,
                   juce::String (VolterraCharacters::names[(size_t) c]) + ": level-matched (h1 sums to 1, gain x" + juce::String (scale, 4)
                       + "), all three kernels by the same factor");

            // The sum itself, on noise and a loud sine, against the plain double sum.
            juce::Random random (1234 + c);
            std::vector<float> x (6000);
            for (size_t i = 0; i < x.size(); ++i)
                x[i] = i < 3000 ? random.nextFloat() * 2.0f - 1.0f : (float) std::sin (twoPi * 330.0 * (double) i / rate);
            const auto expected = reference (played, x);
            VolterraCore core;
            double worst = 0.0;
            for (size_t i = 0; i < x.size(); ++i)
                worst = std::max (worst, std::abs ((double) core.process (x[i], played) - expected[i]));
            check (worst < 1e-5, juce::String (VolterraCharacters::names[(size_t) c]) + ": the sum matches a straight double sum within "
                                     + juce::String (worst, 8) + " (under 1e-5)");
        }
    }

    std::printf ("\nLatency, and the dry path delayed to match\n");
    {
        check (VolterraStage::latencySamples == 60, "the stage's latency is 60 samples (two 181-tap filters at 3x)");

        VolterraKernels identity;
        identity.h1[0] = 1.0f;
        for (const float mix : { 1.0f, 0.5f })
        {
            auto stage = makeStage (0, mix);
            stage->setKernels (identity);
            run (*stage, std::vector<float> (2048, 0.0f));   // the crossfade to the test kernels
            std::vector<float> impulse (512, 0.0f);
            impulse[10] = 0.25f;
            const auto out = run (*stage, impulse);
            size_t peak = 0;
            for (size_t i = 0; i < out.size(); ++i)
                if (std::abs (out[i]) > std::abs (out[peak]))
                    peak = i;
            check (peak == 10 + (size_t) VolterraStage::latencySamples,
                   "MIX " + juce::String (juce::roundToInt (mix * 100.0f)) + "%: an impulse comes out " + juce::String ((int) peak - 10) + " samples late");

            // Below 19 kHz the processed path is the dry one delayed: at any MIX, x delayed by 60.
            for (const double hz : { 1000.0, 15000.0 })
            {
                auto aligned = makeStage (0, mix);
                aligned->setKernels (identity);
                run (*aligned, std::vector<float> (2048, 0.0f));
                const auto x = sine (hz, 4800, 0.1);
                const auto y = run (*aligned, x);
                // The processed path also has the 10 Hz DC blocker (0.6 degrees at 1 kHz): expected
                // is the delayed input, blended at MIX with that input through the same high-pass.
                const double pole = 1.0 - twoPi * (double) VolterraStage::dcBlockerHz / rate;
                double hpIn = 0.0, hpOut = 0.0, worst = 0.0;
                for (size_t i = (size_t) VolterraStage::latencySamples; i < x.size(); ++i)
                {
                    const double dry = (double) x[i - (size_t) VolterraStage::latencySamples];
                    hpOut = dry - hpIn + pole * hpOut;
                    hpIn = dry;
                    if (i >= 2400)
                        worst = std::max (worst, std::abs ((double) y[i] - (dry + (double) mix * (hpOut - dry))));
                }
                check (worst < 1e-4, "MIX " + juce::String (juce::roundToInt (mix * 100.0f)) + "%, " + juce::String (hz / 1000.0, 0)
                                         + " kHz: the output is the input 60 samples late, within " + juce::String (dB (worst / 0.1), 1) + " dB (under -60)");
            }
        }

        auto processor = std::make_unique<NeonSynthProcessor>();
        processor->setRateAndBufferSizeDetails (rate, 512);
        processor->prepareToPlay (rate, 512);
        check (processor->getLatencySamples() == 0, "the processor reports no latency at MIX 0 (the default)");
        setParameter (*processor, "characterMix", 40.0f);
        processor->updateLatency();
        check (processor->getLatencySamples() == VolterraStage::latencySamples, "and 60 samples once MIX is above 0");
        setParameter (*processor, "characterMix", 0.0f);
        processor->updateLatency();
        check (processor->getLatencySamples() == 0, "and none again at MIX 0");
        setParameter (*processor, "characterMix", 100.0f);
        processor->prepareToPlay (96000.0, 512);
        check (processor->getLatencySamples() == VolterraStage::latencySamples, "prepareToPlay reports it too (60 samples at 96 kHz as well)");
    }

    std::printf ("\nMIX 0 is v1.12, sample for sample\n");
    {
        const auto plain = renderProcessor ([] (NeonSynthProcessor&) {}, 40);
        const auto other = renderProcessor ([] (NeonSynthProcessor& p) { setParameter (p, "characterType", 5.0f); }, 40);
        const auto there = renderProcessor ([] (NeonSynthProcessor& p) { setParameter (p, "characterMix", 100.0f); setParameter (p, "characterMix", 0.0f); }, 40);
        check (plain == other && plain == there, "a chord renders identically with MIX 0, whatever CHARACTER is");
        const auto on = renderProcessor ([] (NeonSynthProcessor& p) { setParameter (p, "characterMix", 100.0f); setParameter (p, "characterType", 5.0f); }, 40);
        check (on != plain, "and differently with MIX 100%");
        bool finite = true;
        for (const float v : on)
            finite = finite && std::isfinite (v);
        check (finite, "with MIX 100% every sample is finite");
    }

    std::printf ("\nHarmonics grow with level as x|x| and x^3 predict, and only odd ones appear\n");
    {
        // Single-tap kernels, so the prediction is exact: x^3 of A sin gives a 3rd harmonic of A^3/4
        // (18 dB more for 6 dB more input) and nothing above it; x|x| gives 3rd, 5th, 7th ... all as A^2
        // (12 dB more for 6 dB more). Neither gives any even harmonic.
        VolterraKernels cubic, square;
        cubic.h1[0] = 1.0f;  cubic.h3[0] = 0.1f;
        square.h1[0] = 1.0f; square.h2[0] = 0.1f;
        constexpr double f0 = 1000.0;   // 48 samples a cycle: whole cycles in any multiple of 48
        constexpr size_t settle = 4800, length = 9600;
        struct Levels { double h2, h3, h4, h5; };
        const auto measure = [&] (const VolterraKernels& k, double amplitude)
        {
            auto stage = makeStage (0, 1.0f);
            stage->setKernels (k);
            run (*stage, std::vector<float> (2048, 0.0f));
            const auto out = run (*stage, sine (f0, settle + length, amplitude));
            return Levels { amplitudeAt (out, settle, length, 2 * f0), amplitudeAt (out, settle, length, 3 * f0),
                            amplitudeAt (out, settle, length, 4 * f0), amplitudeAt (out, settle, length, 5 * f0) };
        };
        const auto c1 = measure (cubic, 0.25), c2 = measure (cubic, 0.5);
        const auto s1 = measure (square, 0.25), s2 = measure (square, 0.5);
        const double c3rise = dB (c2.h3 / c1.h3), s3rise = dB (s2.h3 / s1.h3), s5rise = dB (s2.h5 / s1.h5);
        check (std::abs (c3rise - 18.06) < 0.1, "x^3: the 3rd harmonic rises " + juce::String (c3rise, 2) + " dB for 6 dB more input (18.06 predicted)");
        check (std::abs (c2.h3 - 0.1 * 0.125 / 4.0) < 1e-4, "x^3: at A = 0.5 it is 0.1 A^3 / 4 = " + juce::String (0.1 * 0.125 / 4.0, 5) + " (" + juce::String (c2.h3, 5) + ")");
        check (dB (c2.h5 / 0.5) < -100.0, "x^3: no 5th harmonic (" + juce::String (dB (c2.h5 / 0.5), 1) + " dBc)");
        check (std::abs (s3rise - 12.04) < 0.1 && std::abs (s5rise - 12.04) < 0.1,
               "x|x|: the 3rd and 5th rise " + juce::String (s3rise, 2) + " and " + juce::String (s5rise, 2) + " dB for 6 dB more input (12.04 predicted)");
        // sin|sin| = (8 / pi) sum over odd n of (-1)^((n+1)/2) ... : its 3rd harmonic is 8 / (15 pi) of A^2.
        check (std::abs (s2.h3 - 0.1 * 0.25 * 8.0 / (15.0 * juce::MathConstants<double>::pi)) < 1e-4,
               "x|x|: at A = 0.5 the 3rd is 0.1 A^2 8 / (15 pi) = " + juce::String (0.1 * 0.25 * 8.0 / (15.0 * juce::MathConstants<double>::pi), 5)
                   + " (" + juce::String (s2.h3, 5) + ")");
        const double worstEven = std::max ({ c2.h2, c2.h4, s2.h2, s2.h4 });
        check (dB (worstEven / 0.5) < -100.0, "neither makes a 2nd or 4th harmonic (" + juce::String (dB (worstEven / 0.5), 1) + " dBc)");
    }

    std::printf ("\nAliasing: a 5 kHz sine at full level\n");
    {
        // 5 kHz at 48 kHz repeats every 48 samples, so everything in the output sits on a multiple
        // of 1 kHz: multiples of 5 kHz are harmonics, any other is a harmonic folded back.
        for (int c = 0; c < VolterraCharacters::count; ++c)
        {
            auto stage = makeStage (c, 1.0f);
            constexpr size_t settle = 4800, length = 4800;
            const auto out = run (*stage, sine (5000.0, settle + length, 1.0));
            const double fundamental = amplitudeAt (out, settle, length, 5000.0);
            double worst = 0.0;
            int worstHz = 0;
            for (int k = 1; k < 24; ++k)
                if (k % 5 != 0)
                    if (const double a = amplitudeAt (out, settle, length, 1000.0 * k); a > worst)
                    {
                        worst = a;
                        worstHz = 1000 * k;
                    }
            check (dB (worst / fundamental) < -80.0, juce::String (VolterraCharacters::names[(size_t) c]) + ": the worst alias is "
                                                         + juce::String (dB (worst / fundamental), 1) + " dB, at " + juce::String (worstHz / 1000) + " kHz (under -80)");
        }
    }

    std::printf ("\nAliasing: an 8011 Hz sine at -6 and 0 dBFS\n");
    {
        // x|x| is not band-limited: a high tone's 17th and 19th harmonics fold at the 3x rate
        // (144 kHz) back into the audio band, where the decimator cannot remove them. 8011 Hz
        // divides neither 48000 nor 144000, so no folded product lands on a harmonic, as they
        // do for 1, 3 or 8 kHz. Every product of the stage lies at +-k * 8011 Hz modulo
        // 48 kHz; one second gives 1 Hz bins and whole cycles of each. Harmonics fall as n^-3,
        // so k up to 63 covers everything above about -110 dB. Measured worst (Sub Octave, the
        // strongest x|x|): -82.4 dB at -6 dBFS and -77.1 dB at 0 dBFS, at 7813 Hz (k = 17).
        constexpr double f0 = 8011.0;
        constexpr size_t settle = 4800, length = 48000;
        struct Case { double dBFS, limit; };
        for (const Case level : { Case { -6.0, -80.0 }, Case { 0.0, -75.0 } })
            for (int c = 0; c < VolterraCharacters::count; ++c)
            {
                auto stage = makeStage (c, 1.0f);
                const auto out = run (*stage, sine (f0, settle + length, std::pow (10.0, level.dBFS / 20.0)));
                const double fundamental = amplitudeAt (out, settle, length, f0);
                double worst = 0.0;
                int worstHz = 0;
                for (int k = 3; k <= 63; ++k)   // k = 1 and 2 are the harmonics below Nyquist
                {
                    const int folded = (int) std::lround (std::fmod ((double) k * f0, rate));
                    const int hz = folded <= (int) rate / 2 ? folded : (int) rate - folded;
                    if (const double a = amplitudeAt (out, settle, length, (double) hz); a > worst)
                    {
                        worst = a;
                        worstHz = hz;
                    }
                }
                check (dB (worst / fundamental) < level.limit,
                       juce::String (VolterraCharacters::names[(size_t) c]) + " at " + juce::String (level.dBFS, 0)
                           + " dBFS: the worst alias is " + juce::String (dB (worst / fundamental), 1) + " dB, at "
                           + juce::String (worstHz) + " Hz (under " + juce::String (level.limit, 0) + ")");
            }
    }

    std::printf ("\nA minute of loud noise: no NaN, no DC\n");
    {
        auto stage = makeStage (0, 1.0f);
        juce::Random random (99);
        std::vector<float> left (48000), right (48000);
        bool finite = true;
        double peak = 0.0;
        std::array<double, 2> sums {};
        for (int second = 0; second < 60; ++second)
        {
            stage->setCharacter (second % VolterraCharacters::count);   // every set, ten seconds each in all
            for (size_t i = 0; i < left.size(); ++i)
            {
                left[i]  = random.nextFloat() * 2.0f - 1.0f;
                right[i] = 0.3f + 0.7f * (random.nextFloat() * 2.0f - 1.0f);   // with an offset, like an asymmetric wave
            }
            for (size_t start = 0; start < left.size(); start += 480)
            {
                float* channels[] = { left.data() + start, right.data() + start };
                stage->process (channels, 2, 480);
            }
            for (size_t ch = 0; ch < 2; ++ch)
                for (const float v : ch == 0 ? left : right)
                {
                    finite = finite && std::isfinite (v);
                    peak = std::max (peak, (double) std::abs (v));
                    if (second > 0)   // after the DC blocker has settled on the right channel's offset
                        sums[ch] += (double) v;
                }
        }
        // Uniform noise of +-1 averages to within about 0.0003 over 59 s by chance alone.
        const double meanLeft = sums[0] / (59.0 * 48000.0), meanRight = sums[1] / (59.0 * 48000.0);
        check (finite, "every sample is finite");
        check (std::abs (meanLeft) < 0.002 && std::abs (meanRight) < 0.002,
               "no DC: the output averages " + juce::String (meanLeft, 5) + " and " + juce::String (meanRight, 5) + " (the right input averages 0.3)");
        check (peak < 4.0, "the output stays bounded (peak " + juce::String (peak, 2) + ")");

        // An offset input: the processed path's DC blocker removes what x|x| makes of it.
        auto offsetStage = makeStage (4, 1.0f);
        std::vector<float> pulse (96000);
        for (size_t i = 0; i < pulse.size(); ++i)
            pulse[i] = (i % 480) < 48 ? 0.9f : -0.1f;   // a 10% pulse wave, no DC of its own
        const auto out = run (*offsetStage, pulse);
        double sum = 0.0;
        for (size_t i = 48000; i < out.size(); ++i)
            sum += (double) out[i];
        check (std::abs (sum / 48000.0) < 1e-3, "a 10% pulse through Sub Octave comes out without DC (" + juce::String (sum / 48000.0, 6) + ")");
    }

    std::printf ("\nCHARACTER changes do not click\n");
    {
        auto stage = makeStage (0, 1.0f);
        auto out = sine (220.0, 48000, 0.5);
        double steadyStep = 0.0, switchStep = 0.0;
        for (size_t start = 0; start < out.size(); start += 480)
        {
            if (start % 4800 == 0)
                stage->setCharacter ((int) (start / 4800) % VolterraCharacters::count);
            float* channel = out.data() + start;
            stage->process (&channel, 1, 480);
        }
        for (size_t i = 4800; i < out.size(); ++i)
        {
            // The second difference shows a click; within 10 ms of a change, compare with elsewhere.
            const double step = std::abs ((double) out[i] - 2.0 * (double) out[i - 1] + (double) out[i - 2]);
            if (i % 4800 < 480)
                switchStep = std::max (switchStep, step);
            else
                steadyStep = std::max (steadyStep, step);
        }
        check (switchStep < 1.5 * steadyStep, "around a change the curve bends no more sharply than elsewhere (" + juce::String (switchStep, 5)
                                                   + " against " + juce::String (steadyStep, 5) + ")");
    }

    std::printf ("\nWhat each set does (for the manual): 220 Hz sine, MIX 100%%, 48 kHz\n");
    {
        std::printf ("  %-15s %6s  %-44s %-44s  level at 100 Hz / 1k / 5k / 10k / 15k / 20k (dB)\n", "", "input", "harmonics 2..7 (dB below the fundamental)", "");
        for (int c = 0; c < VolterraCharacters::count; ++c)
        {
            for (const double level : { 0.0, -6.0, -18.0 })
            {
                auto stage = makeStage (c, 1.0f);
                constexpr size_t settle = 4800, length = 48000;   // 220 Hz: whole cycles in 1 s
                const double amplitude = juce::Decibels::decibelsToGain (level);
                const auto out = run (*stage, sine (220.0, settle + length, amplitude));
                const double fundamental = amplitudeAt (out, settle, length, 220.0);
                juce::String row;
                for (int h = 2; h <= 7; ++h)
                    row << juce::String (dB (amplitudeAt (out, settle, length, 220.0 * h) / fundamental), 1).paddedLeft (' ', 7);
                std::printf ("  %-15s %4.0f   gain %5.1f dB, %s", VolterraCharacters::names[(size_t) c], level, dB (fundamental / amplitude), row.toRawUTF8());
                if (level < -10.0)
                {
                    // The linear response, at a level where the nonlinear terms are negligible.
                    juce::String response;
                    for (const double hz : { 100.0, 1000.0, 5000.0, 10000.0, 15000.0, 20000.0 })
                    {
                        auto quiet = makeStage (c, 1.0f);
                        const auto q = run (*quiet, sine (hz, 4800 + 4800, 0.001));
                        response << juce::String (dB (amplitudeAt (q, 4800, 4800, hz) / 0.001), 1).paddedLeft (' ', 6);
                    }
                    std::printf ("  %s", response.toRawUTF8());
                }
                std::printf ("\n");
            }
        }
    }

    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
