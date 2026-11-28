// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    The ring modulator and FM of v1.13.0 (dsp/RingFm.h, the oscillators' phase input in
    dsp/Oscillator.h, and the voice).

    The stages alone:
      - a sine through the ring at RATIO 2 and MIX 100% is exactly f0 and 3 f0, each at half
        the level, and nothing else above -100 dB;
      - FM's sidebands at f0 + n fm follow the Bessel functions |Jn (INDEX)| within 0.5 dB
        (INDEX 1, 2.4 and 5), on the sine and on CUSTOM's one-harmonic wave;
      - the carrier's level stays within 1e-6 of 1 over a minute, steady and with its pitch
        moving every sample, and its frequency is RATIO x the pitch (or HZ with TRACK off).
    Through the processor:
      - MIX 0 and INDEX 0 render bit-identically to a session that never touches the five new
        parameters, whatever RATIO, HZ and TRACK say, on every source (that the defaults render
        as v1.12.0 did is checked by tests/compare_versions.py against the release);
      - TRACK follows a pitch bend: a sine ring-modulated at RATIO 1 sounds at twice its bent pitch;
      - click tests: turning MIX and INDEX while a note sounds never steps the output more
        than 1.1 x the larger of the two steady settings' own largest step;
      - the stages render finite audio on every source, with CHOP, Fold and NAIVE on too.

    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target RingFmTests
    Run the resulting RingFmTests executable; it exits non-zero on failure.
*/
#include "plugin/NeonSynthProcessor.h"
#include "dsp/RingFm.h"
#include "dsp/Oscillator.h"
#include "dsp/Wavetable.h"
#include <algorithm>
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
    constexpr double twoPi = juce::MathConstants<double>::twoPi;

    /** The level of the component at `hz` in x (rectangular window: x must hold whole cycles of it). */
    double levelAt (const std::vector<float>& x, double hz)
    {
        double re = 0.0, im = 0.0;
        for (size_t i = 0; i < x.size(); ++i)
        {
            const double a = twoPi * hz * (double) i / rate;
            re += (double) x[i] * std::cos (a);
            im += (double) x[i] * std::sin (a);
        }
        return 2.0 * std::sqrt (re * re + im * im) / (double) x.size();
    }

    double db (double level)   { return 20.0 * std::log10 (std::max (level, 1.0e-12)); }

    /** Bessel function of the first kind Jn (x), from its power series (fine for x <= 10 in double). */
    double besselJ (int n, double x)
    {
        n = std::abs (n);   // |J-n| = |Jn|
        double term = std::pow (0.5 * x, n);
        for (int k = 1; k <= n; ++k)
            term /= (double) k;
        double sum = term;
        for (int k = 1; k < 60; ++k)
        {
            term *= -(0.25 * x * x) / ((double) k * (double) (k + n));
            sum += term;
        }
        return sum;
    }

    RingFmCarrier makeCarrier (const RingFmSettings& s)
    {
        RingFmCarrier c;
        c.set (s);
        c.prepare (rate);   // starts at the settings, with no glide
        return c;
    }

    //==========================================================================
    void ringTests()
    {
        std::printf ("Ring modulation\n");
        char what[256];

        // 4096 samples hold exactly 32 cycles of 375 Hz (and 96 of 1125 Hz): every component on a bin.
        constexpr int n = 4096;
        constexpr double f0 = 375.0;
        PolyBlepOscillator sine;
        sine.prepare (rate);
        sine.setFrequency ((float) f0, rate);

        RingFmSettings s;
        s.ratio = 2.0f;
        s.mix = 1.0f;
        auto carrier = makeCarrier (s);
        carrier.beginBlock (f0 / rate);

        std::vector<float> out ((size_t) n);
        for (auto& v : out)
            v = carrier.ring (sine.nextSample(), carrier.next());

        const double atF0 = levelAt (out, f0), at3F0 = levelAt (out, 3.0 * f0);
        std::snprintf (what, sizeof (what), "RATIO 2, MIX 100%%: f0 at %.3f dB and 3 f0 at %.3f dB (both -6.021: half the sine each)", db (atF0), db (at3F0));
        check (std::abs (db (atF0) - db (0.5)) < 0.01 && std::abs (db (at3F0) - db (0.5)) < 0.01, what);

        // Every other bin: the FFT of the whole block, in double.
        std::vector<double> re ((size_t) n), im ((size_t) n, 0.0);
        for (size_t i = 0; i < (size_t) n; ++i)
            re[i] = out[i];
        double loudestOther = 0.0;
        for (int k = 0; k <= n / 2; ++k)
        {
            if (k == 32 || k == 96)
                continue;
            double r = 0.0, m = 0.0;
            for (int i = 0; i < n; ++i)
            {
                const double a = twoPi * (double) k * (double) i / (double) n;
                r += re[(size_t) i] * std::cos (a);
                m += re[(size_t) i] * std::sin (a);
            }
            loudestOther = std::max (loudestOther, 2.0 * std::sqrt (r * r + m * m) / (double) n);
        }
        std::snprintf (what, sizeof (what), "nothing else: the loudest other bin is %.1f dB (under -100)", db (loudestOther));
        check (db (loudestOther) < -100.0, what);

        // MIX 50%: (1 - MIX) x + MIX x c, sample for sample; 3 f0 at half its MIX 100% level.
        s.mix = 0.5f;
        auto half = makeCarrier (s);
        half.beginBlock (f0 / rate);
        PolyBlepOscillator sine2;
        sine2.prepare (rate);
        sine2.setFrequency ((float) f0, rate);
        float worst = 0.0f;
        for (auto& v : out)
        {
            const float x = sine2.nextSample(), c = half.next();
            v = half.ring (x, c);
            worst = std::max (worst, std::abs (v - (0.5f * x + 0.5f * x * c)));
        }
        std::snprintf (what, sizeof (what), "MIX 50%%: within %.1e of 0.5 x + 0.5 x c, and 3 f0 at %.3f dB (-12.041)", (double) worst, db (levelAt (out, 3.0 * f0)));
        check (worst < 1.0e-6f && std::abs (db (levelAt (out, 3.0 * f0)) - db (0.25)) < 0.01, what);
    }

    //==========================================================================
    /** One second of a phase-modulated oscillator: f0 6 kHz, the carrier at 500 Hz (TRACK off). */
    template <typename MakeSample>
    std::vector<float> fmSecond (float fmIndex, MakeSample&& sampleAt)
    {
        RingFmSettings s;
        s.track = false;
        s.hz = 500.0f;
        s.index = fmIndex;
        auto carrier = makeCarrier (s);
        std::vector<float> out ((size_t) rate);
        constexpr int block = 512;
        for (size_t i = 0; i < out.size(); ++i)
        {
            if (i % block == 0)
                carrier.beginBlock (0.0);   // TRACK off: the note's step is not used
            const float c = carrier.next();
            const float indexNow = carrier.nextIndex();
            PhaseModulation pm;
            pm.offset = RingFmCarrier::phaseOffset (c, indexNow);
            pm.maxSlope = carrier.phaseOffsetSlope (indexNow);
            out[i] = sampleAt (pm);
        }
        return out;
    }

    void besselTests()
    {
        std::printf ("\nFM: the sidebands follow the Bessel functions\n");
        char what[256];
        constexpr double f0 = 6000.0, fm = 500.0;

        // CUSTOM with one harmonic (a sine, from tables) must be modulated just as the sine is.
        HarmonicSpectrum spectrum = HarmonicSpectrum::sine();
        auto tables = std::make_unique<WavetableSet>();
        tables->build (spectrum);

        for (const float fmIndex : { 1.0f, 2.4f, 5.0f })
        {
            for (const bool custom : { false, true })
            {
                PolyBlepOscillator osc;
                osc.prepare (rate);
                osc.setFrequency ((float) f0, rate);
                osc.setCustom (custom, 1, custom ? tables.get() : nullptr);   // from the first cycle boundary (2 samples in 16 before it)
                const auto out = fmSecond (fmIndex, [&osc] (PhaseModulation pm) { return osc.nextSample (pm); });

                // A CUSTOM table peaks at 4/pi x its level (1/(4/pi)): 1, as the sine does.
                double worst = 0.0;
                int compared = 0;
                for (int k = -10; k <= 10; ++k)
                {
                    const double expected = std::abs (besselJ (k, fmIndex));
                    if (expected < 0.03)   // near a zero of Jn the dB error means nothing
                        continue;
                    const double measured = levelAt (out, f0 + k * fm);
                    worst = std::max (worst, std::abs (db (measured) - db (expected)));
                    ++compared;
                }
                std::snprintf (what, sizeof (what), "%s, INDEX %.1f: %d sidebands, worst %.3f dB from |Jn (INDEX)| (under 0.5)",
                               custom ? "CUSTOM (one harmonic)" : "sine", (double) fmIndex, compared, worst);
                check (compared >= 3 && worst < 0.5, what);
            }
        }

        // Random and the saw take the same offset: finite, bounded output at the largest INDEX.
        RandomStepOscillator random;
        random.prepare (rate);
        random.reseed (7);
        random.setFrequency (220.0f, rate);
        const auto randomOut = fmSecond (RingFmSettings::maxIndex, [&random] (PhaseModulation pm) { return random.nextSample (pm); });
        PolyBlepOscillator saw;
        saw.prepare (rate);
        saw.setWaveform (PolyBlepOscillator::sawtooth);
        saw.setFrequency (220.0f, rate);
        const auto sawOut = fmSecond (RingFmSettings::maxIndex, [&saw] (PhaseModulation pm) { return saw.nextSample (pm); });
        const auto bounded = [] (const std::vector<float>& x)
        {
            return std::all_of (x.begin(), x.end(), [] (float v) { return std::isfinite (v) && std::abs (v) < 2.0f; });
        };
        check (bounded (randomOut) && bounded (sawOut), "Random and the saw at INDEX 10: finite and within +-2");
    }

    //==========================================================================
    void carrierTests()
    {
        std::printf ("\nThe carrier\n");
        char what[256];
        constexpr int block = 512;
        const auto minute = (juce::int64) (60.0 * rate);

        // Steady: 60 s at 440 x 1.41 Hz, its level read at the end of every block.
        {
            RingFmSettings s;
            s.ratio = 1.41f;
            s.mix = 1.0f;
            auto carrier = makeCarrier (s);
            double worst = 0.0;
            juce::int64 crossings = 0;
            float last = 0.0f;
            for (juce::int64 i = 0; i < minute; ++i)
            {
                if (i % block == 0)
                    carrier.beginBlock (440.0 / rate);
                const float c = carrier.next();
                if (last < 0.0f && c >= 0.0f)
                    ++crossings;
                last = c;
                if (i % block == block - 1)
                    worst = std::max (worst, std::abs (carrier.getLevel() - 1.0));
            }
            std::snprintf (what, sizeof (what), "steady, a minute: level within %.2e of 1 (under 1e-6)", worst);
            check (worst < 1.0e-6, what);
            const double expected = 60.0 * 440.0 * 1.41;
            std::snprintf (what, sizeof (what), "TRACK on, RATIO 1.41 at 440 Hz: %lld cycles in a minute (%.0f expected)", (long long) crossings, expected);
            check (std::abs ((double) crossings - expected) <= 1.0, what);
        }

        // The pitch moving every sample (a 5 Hz, one-semitone vibrato), so the rotation follows it.
        {
            RingFmSettings s;
            s.ratio = 3.0f;
            s.mix = 1.0f;
            auto carrier = makeCarrier (s);
            double worst = 0.0, phase = 0.0;
            float worstError = 0.0f;
            for (juce::int64 i = 0; i < minute; ++i)
            {
                if (i % block == 0)
                    carrier.beginBlock (330.0 / rate);
                const float ratio = (float) std::exp2 (std::sin (twoPi * 5.0 * (double) i / rate) / 12.0);
                const float c = carrier.next (ratio);
                phase += twoPi * 3.0 * 330.0 * (double) ratio / rate;   // the exact phase, in double
                if (i < (juce::int64) rate)                             // its first second against the exact sine
                    worstError = std::max (worstError, std::abs (c - (float) std::sin (phase)));
                if (i % block == block - 1)
                    worst = std::max (worst, std::abs (carrier.getLevel() - 1.0));
            }
            std::snprintf (what, sizeof (what), "with vibrato, a minute: level within %.2e of 1 (under 1e-6)", worst);
            check (worst < 1.0e-6, what);
            std::snprintf (what, sizeof (what), "with vibrato: within %.1e of the exact sine over its first second (under 1e-5)", (double) worstError);
            check (worstError < 1.0e-5f, what);
        }

        // TRACK off: HZ, whatever the note.
        {
            RingFmSettings s;
            s.track = false;
            s.hz = 1000.0f;
            s.mix = 1.0f;
            auto carrier = makeCarrier (s);
            carrier.beginBlock (220.0 / rate);
            std::snprintf (what, sizeof (what), "TRACK off: the carrier runs at HZ (%.2f Hz)", (double) carrier.getStep() * rate);
            check (std::abs ((double) carrier.getStep() * rate - 1000.0) < 0.01, what);
        }

        // MIX 0 and INDEX 0: inactive, so the voice skips it; either on: active.
        {
            check (! makeCarrier ({}).isActive(), "MIX 0 and INDEX 0: inactive (the voice runs v1.12's code)");
            RingFmSettings s;
            s.index = 0.5f;
            check (makeCarrier (s).isActive() && makeCarrier (s).fmActive() && ! makeCarrier (s).ringActive(), "INDEX alone: FM on, the ring off");
        }
    }

    //==========================================================================
    // Through the processor.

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

    Event noteOn  (double seconds, int note, int velocity = 100) { return { (juce::int64) (seconds * rate), juce::MidiMessage::noteOn (1, note, (juce::uint8) velocity), {}, 0.0f }; }
    Event noteOff (double seconds, int note)                     { return { (juce::int64) (seconds * rate), juce::MidiMessage::noteOff (1, note), {}, 0.0f }; }
    Event midiAt  (double seconds, const juce::MidiMessage& m)   { return { (juce::int64) (seconds * rate), m, {}, 0.0f }; }
    Event change  (double seconds, const juce::String& id, float value)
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
        }
        p->releaseResources();
        return audio;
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

    /** Frequency of a clean tone between two times, from its rising zero crossings (about its mean). */
    double frequency (const std::vector<float>& x, double fromSeconds, double toSeconds)
    {
        const auto first = (size_t) (fromSeconds * rate), last = std::min (x.size(), (size_t) (toSeconds * rate));
        double mean = 0.0;
        for (size_t i = first; i < last; ++i)
            mean += x[i];
        mean /= (double) (last - first);
        double firstCrossing = -1.0, lastCrossing = -1.0;
        int crossings = 0;
        for (size_t i = first + 1; i < last; ++i)
        {
            const double a = x[i - 1] - mean, b = x[i] - mean;
            if (a < 0.0 && b >= 0.0)
            {
                const double t = (double) (i - 1) + a / (a - b);
                if (firstCrossing < 0.0)
                    firstCrossing = t;
                lastCrossing = t;
                ++crossings;
            }
        }
        return crossings < 2 ? 0.0 : (crossings - 1) * rate / (lastCrossing - firstCrossing);
    }

    void processorTests()
    {
        std::printf ("\nThrough the processor\n");
        char what[256];

        // MIX 0 and INDEX 0 with RATIO, HZ and TRACK moved: bit-identical to the untouched defaults.
        const std::vector<Event> notes { noteOn (0.0, 57), noteOn (0.05, 64), noteOff (0.3, 57), noteOn (0.35, 69), noteOff (0.5, 64), noteOff (0.55, 69) };
        const char* sources[] = { "Oscillator", "Sample", "Granular", "Random" };
        for (int source = 0; source < 4; ++source)
        {
            const auto base = [source] (NeonSynthProcessor& p)
            {
                setParameter (p, "voiceCount", 16.0f);
                setParameter (p, "source", (float) source);
                setParameter (p, "waveform", 3.0f);
                setParameter (p, "chopOvertone", 100.0f);
                setParameter (p, "foldMix", 50.0f);
                setParameter (p, "lfoPitch", 1.0f);   // the pitch moves: the pitched path too
            };
            const auto untouched = render (base, notes, 0.7);
            const auto moved = render ([base] (NeonSynthProcessor& p)
                                       {
                                           base (p);
                                           setParameter (p, "ringRatio", 3.7f);
                                           setParameter (p, "ringHz", 1234.0f);
                                           setParameter (p, "ringTrack", 0.0f);
                                           setParameter (p, "ringMix", 0.0f);
                                           setParameter (p, "fmIndex", 0.0f);
                                       }, notes, 0.7);
            std::snprintf (what, sizeof (what), "%s: MIX 0 and INDEX 0 with RATIO, HZ and TRACK moved render bit for bit as the defaults", sources[source]);
            check (identical (untouched, moved), what);

            // Both stages on: something changes, and it stays finite.
            const auto on = render ([base] (NeonSynthProcessor& p)
                                    {
                                        base (p);
                                        setParameter (p, "naive", 1.0f);
                                        setParameter (p, "ringRatio", 1.41f);
                                        setParameter (p, "ringMix", 70.0f);
                                        setParameter (p, "fmIndex", 6.0f);
                                    }, notes, 0.7);
            std::snprintf (what, sizeof (what), "%s: MIX 70%% and INDEX 6 (NAIVE, CHOP, Fold on) change the sound and stay finite", sources[source]);
            check (! identical (untouched, on) && std::all_of (on.begin(), on.end(), [] (float v) { return std::isfinite (v); }), what);
        }

        // TRACK follows the pitch bend: A3 bent up an octave, ring at RATIO 1 (sine x sine) sounds at 2 x 440 Hz.
        {
            const auto bent = render ([] (NeonSynthProcessor& p)
                                      {
                                          setParameter (p, "voiceCount", 1.0f);
                                          setParameter (p, "bendRange", 12.0f);
                                          setParameter (p, "ringMix", 100.0f);
                                      },
                                      { midiAt (0.0, juce::MidiMessage::pitchWheel (1, 16383)), noteOn (0.01, 57, 127) }, 0.6);
            const double hz = frequency (bent, 0.3, 0.6);
            std::snprintf (what, sizeof (what), "TRACK on, A3 bent up an octave, RATIO 1: the product sounds at %.2f Hz (880)", hz);
            check (std::abs (hz - 880.0) < 0.5, what);
        }

        // Click tests: one sine voice (A4), MIX and INDEX turned while it sounds.
        struct Case { const char* id; float low, high; };
        for (const auto& c : { Case { "ringMix", 0.0f, 100.0f }, Case { "fmIndex", 0.0f, 5.0f } })
        {
            const char* const id = c.id;
            const auto settle = [id] (float value)
            {
                return [id, value] (NeonSynthProcessor& p)
                {
                    setParameter (p, "voiceCount", 1.0f);
                    setParameter (p, "ringRatio", 1.41f);
                    setParameter (p, id, value);
                };
            };
            const float steadyLow  = largestStep (render (settle (c.low),  { noteOn (0.0, 69, 127) }, 0.5), 0.1, 0.5);
            const float steadyHigh = largestStep (render (settle (c.high), { noteOn (0.0, 69, 127) }, 0.5), 0.1, 0.5);
            const float limit = 1.1f * std::max (steadyLow, steadyHigh);
            const auto turned = render (settle (c.low),
                                        { noteOn (0.0, 69, 127), change (0.1, c.id, c.high), change (0.2, c.id, c.low),
                                          change (0.3, c.id, 0.6f * c.high), change (0.35, c.id, c.high), change (0.45, c.id, c.low) }, 0.6, 64);
            std::snprintf (what, sizeof (what), "%s turned while a note sounds: largest step %.4f (steady: %.4f and %.4f)",
                           c.id, largestStep (turned, 0.05, 0.6), steadyLow, steadyHigh);
            check (largestStep (turned, 0.05, 0.6) <= limit, what);
        }
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;   // the processor's message-thread parts

    ringTests();
    besselTests();
    carrierTests();
    processorTests();

    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "SOME TESTS FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
