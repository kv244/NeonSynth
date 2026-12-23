// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    The feedback stage of v1.14.0 (dsp/Feedback.h and the voice's loop in NeonSynthVoice.h).

    The stage alone:
      - all three amounts at 0: inactive, so the voice runs v1.13's code;
      - the soft clip: odd, monotonic, bounded by 1 and within 1e-4 of tanh;
      - the delay line, read with its Hermite tap, delays a tone by the fractional length asked.
    Through the processor (the gates of the v1.14.0 plan):
      - amounts at 0 with TUNE moved: bit-identical to the untouched defaults on every source
        (that the defaults render as v1.13.0 did is tests/compare_versions.py's job);
      - no NaN, no Inf: 10 s per route at +-100% (DELAY +-98%), every source, RES 100%, FOLD
        at DRIVE 10 and MIX 100%, at 44.1, 48, 96 and 192 kHz;
      - DC: the mean of the last 5 s of each of those renders under -60 dBFS;
      - sustained level: a held note at each route's full amount stays under the soft clipper's
        ceiling with the clipper engaged (above -6 dBFS) for at most 1% of samples; released,
        the voice ends (exact silence) within RELEASE + 2 s;
      - comb tuning: DELAY's lowest spectral peak within 5 cents of f0 / TUNE (positive amount)
        and half that (negative) across MIDI 36-96;
      - zipper-free: turning each amount and TUNE while a note plays stays under the click
        threshold RingFmTests uses (1.1 x the larger steady setting's largest step);
      - -> PITCH's aliasing at MIDI 96, measured as OscillatorTests measures it, printed against
        v1.13's FM at the same peak deviation.
    v1.16.5, LFO FEEDBACK (lfoTests()):
      - the stage scales each route by the LFO's 1 + LFO x depth and clamps it to its range; a route
        at 0 stays 0 and the stage stays off;
      - the modulation builds the scale per sample, and none at all at 0;
      - through the processor: at 0 with a route on, and at +-100% with every route at 0, bit for
        bit the render without it on every source; with a route on, it moves the sound, finitely.

    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target FeedbackTests
    Run the resulting FeedbackTests executable; it exits non-zero on failure.
*/
#include "plugin/NeonSynthProcessor.h"
#include "dsp/Feedback.h"
#include "dsp/Modulation.h"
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

    constexpr double twoPi = juce::MathConstants<double>::twoPi;
    double db (double level)   { return 20.0 * std::log10 (std::max (level, 1.0e-12)); }

    //==========================================================================
    void stageTests()
    {
        std::printf ("The stage alone\n");
        char what[256];
        constexpr double rate = 48000.0;

        {
            FeedbackStage stage;
            stage.prepare (rate);
            check (! stage.isActive (true) && ! stage.isActive (false), "all amounts at 0: inactive (the voice runs v1.13's code)");
            FeedbackSettings s;
            s.tune = 3.0f;
            stage.set (s);
            check (! stage.isActive (true), "TUNE alone does not switch the stage on");
            s.pitch = 0.5f;
            stage.set (s);
            check (stage.isActive (true) && ! stage.isActive (false), "-> PITCH: active on Oscillator and Random only");
            s.pitch = 0.0f;
            s.delay = -0.3f;
            stage.set (s);
            stage.snapToSettings();
            check (stage.isActive (false) && stage.isActive (true), "-> DELAY: active on every source");
            s.delay = 2.0f;
            stage.set (s);
            check (stage.getSettings().delay == FeedbackSettings::maxDelayAmount, "DELAY is capped at 98%");
        }

        {
            double worst = 0.0;
            bool monotonic = true, odd = true, bounded = true;
            float previous = -2.0f;
            for (int i = -80000; i <= 80000; ++i)
            {
                const float x = (float) i * 1.0e-4f;
                const float y = FeedbackStage::softClip (x);
                worst = std::max (worst, std::abs ((double) y - std::tanh ((double) x)));
                monotonic = monotonic && y >= previous - 4.0e-7f;   // to within float rounding near +-1 (under 7 ulp)
                odd = odd && FeedbackStage::softClip (-x) == -y;
                bounded = bounded && std::abs (y) <= 1.0f;
                previous = y;
            }
            std::snprintf (what, sizeof (what), "soft clip: odd (%s), monotonic to 7 ulp (%s), within +-1 (%s) and within %.1e of tanh (under 1e-4)",
                           odd ? "yes" : "NO", monotonic ? "yes" : "NO", bounded ? "yes" : "NO", worst);
            check (monotonic && odd && bounded && worst < 1.0e-4, what);
        }

        // A 750 Hz tone at -40 dBFS (linear in the soft clip) through a 37.3-sample delay at 98%:
        // the return is 0.98 x the tone 37.3 samples ago (the DC blocker's 0.8 degrees aside).
        {
            FeedbackStage stage;
            FeedbackSettings s;
            s.delay = 0.98f;
            stage.set (s);
            stage.prepare (rate);
            constexpr double hz = 750.0, amplitude = 0.01, delay = 37.3;
            stage.setDelayTarget ((float) delay, 0.0f);
            stage.snapDelay();
            double worst = 0.0;
            for (int n = 0; n < 24000; ++n)
            {
                stage.beginSample();
                const float r = stage.delayReturn();
                if (n > 4800)
                {
                    // The DC blocker's lead at 750 Hz, taken out of the comparison.
                    const double lead = stage.dcBlockerLead (twoPi * hz / rate);
                    const double expected = 0.98 * amplitude * std::sin (twoPi * hz * ((double) n - delay) / rate + lead);
                    worst = std::max (worst, std::abs ((double) r - expected));
                }
                stage.push ((float) (amplitude * std::sin (twoPi * hz * (double) n / rate)));
            }
            std::snprintf (what, sizeof (what), "the Hermite tap delays a 750 Hz tone by 37.3 samples: within %.1e of it (%.2f%% of its level, under 0.5%%)",
                           worst, 100.0 * worst / amplitude);
            check (worst < 0.005 * amplitude, what);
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
        double seconds;
        juce::MidiMessage message;
        juce::String parameter {};
        float value = 0.0f;
    };

    Event noteOn  (double seconds, int note, int velocity = 127) { return { seconds, juce::MidiMessage::noteOn (1, note, (juce::uint8) velocity), {}, 0.0f }; }
    Event noteOff (double seconds, int note)                     { return { seconds, juce::MidiMessage::noteOff (1, note), {}, 0.0f }; }
    Event change  (double seconds, const juce::String& id, float value) { return { seconds, juce::MidiMessage(), id, value }; }

    using Configure = std::function<void (NeonSynthProcessor&)>;

    /** The left channel of `seconds` at `rate` through a fresh processor: width 0, sustain 1,
        release 50 ms, then `configure`, then the events. */
    std::vector<float> render (const Configure& configure, const std::vector<Event>& events, double seconds,
                               double rate = 48000.0, int blockSize = 256)
    {
        auto p = std::make_unique<NeonSynthProcessor>();
        setParameter (*p, "width", 0.0f);
        setParameter (*p, "sustain", 1.0f);
        setParameter (*p, "release", 0.05f);
        configure (*p);
        p->setRateAndBufferSizeDetails (rate, blockSize);
        p->prepareToPlay (rate, blockSize);

        std::vector<float> audio;
        audio.reserve ((size_t) (seconds * rate) + (size_t) blockSize);
        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi;
        const auto total = (juce::int64) (seconds * rate);
        for (juce::int64 start = 0; start < total; start += blockSize)
        {
            midi.clear();
            for (const auto& e : events)
            {
                const auto at = (juce::int64) (e.seconds * rate);
                if (e.parameter.isNotEmpty())
                {
                    if (at > start - blockSize && at <= start)
                        setParameter (*p, e.parameter, e.value);
                }
                else if (at >= start && at < start + blockSize)
                {
                    midi.addEvent (e.message, (int) (at - start));
                }
            }
            p->processBlock (buffer, midi);
            audio.insert (audio.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + blockSize);
        }
        p->releaseResources();
        audio.resize ((size_t) total);
        return audio;
    }

    bool identical (const std::vector<float>& a, const std::vector<float>& b)
    {
        return a.size() == b.size() && std::memcmp (a.data(), b.data(), a.size() * sizeof (float)) == 0;
    }

    float largestStep (const std::vector<float>& x, double fromSeconds, double toSeconds, double rate = 48000.0)
    {
        float most = 0.0f;
        for (auto i = (size_t) (fromSeconds * rate) + 1; i < std::min (x.size(), (size_t) (toSeconds * rate)); ++i)
            most = std::max (most, std::abs (x[i] - x[i - 1]));
        return most;
    }

    const char* sourceNames[] = { "Oscillator", "Sample", "Granular", "Random" };

    struct Route { const char* id; const char* name; float full; };
    const Route routes[] = { { "fbPitch", "PITCH", 100.0f }, { "fbFold", "FOLD", 100.0f }, { "fbDelay", "DELAY", 98.0f } };

    //==========================================================================
    void identityTests()
    {
        std::printf ("\nAmounts at 0\n");
        char what[256];
        const std::vector<Event> notes { noteOn (0.0, 45), noteOn (0.05, 64), noteOff (0.3, 45), noteOn (0.35, 81), noteOff (0.5, 64), noteOff (0.55, 81) };
        for (int source = 0; source < 4; ++source)
        {
            const Configure base = [source] (NeonSynthProcessor& p)
            {
                setParameter (p, "voiceCount", 16.0f);
                setParameter (p, "source", (float) source);
                setParameter (p, "waveform", 3.0f);
                setParameter (p, "foldMix", 50.0f);
                setParameter (p, "fmIndex", 2.0f);
                setParameter (p, "lfoPitch", 1.0f);
            };
            const auto untouched = render (base, notes, 0.8);
            const auto moved = render ([base] (NeonSynthProcessor& p) { base (p); setParameter (p, "fbTune", 2.7f); }, notes, 0.8);
            // A route switched on and back off before the notes: the stage comes to rest and the
            // voices run v1.13's code again.
            const auto backOff = render (base, { change (0.0, "fbDelay", 50.0f), change (0.0, "fbPitch", -50.0f),
                                                 change (0.02, "fbDelay", 0.0f), change (0.02, "fbPitch", 0.0f) }, 0.04);
            const auto quiet = std::all_of (backOff.begin(), backOff.end(), [] (float v) { return v == 0.0f; });
            std::snprintf (what, sizeof (what), "%s: amounts at 0 with TUNE moved render bit for bit as the defaults", sourceNames[source]);
            check (identical (untouched, moved) && quiet, what);
        }
    }

    //==========================================================================
    void lfoTests()   // v1.16.5
    {
        std::printf ("\nLFO FEEDBACK (v1.16.5)\n");
        char what[256];
        {
            FeedbackStage stage;
            stage.prepare (48000.0);
            FeedbackSettings s;
            s.pitch = 0.5f;
            s.fold = -0.6f;
            s.delay = 0.9f;
            stage.set (s);
            stage.snapToSettings();
            stage.beginSample (1.5f);
            const bool scaled = juce::approximatelyEqual (stage.getPitchAmount(), 0.75f) && juce::approximatelyEqual (stage.getFoldAmount(), -0.9f)
                             && stage.getDelayAmount() == FeedbackSettings::maxDelayAmount;
            stage.beginSample (2.0f);
            const bool clamped = stage.getPitchAmount() == 1.0f && stage.getFoldAmount() == -1.0f && stage.getDelayAmount() == FeedbackSettings::maxDelayAmount;
            stage.beginSample (0.0f);
            const bool off = stage.getPitchAmount() == 0.0f && stage.getFoldAmount() == 0.0f && stage.getDelayAmount() == 0.0f;
            stage.beginSample (1.0f);
            const bool unity = stage.getPitchAmount() == 0.5f && stage.getFoldAmount() == -0.6f && juce::approximatelyEqual (stage.getDelayAmount(), 0.9f);
            check (scaled, "each route is scaled by 1 + LFO x depth (1.5: PITCH 50% -> 75%, FOLD -60% -> -90%)");
            check (clamped, "... and clamped to its range (x 2: PITCH and FOLD at +-100%, DELAY at 98%)");
            check (off && unity, "a scale of 0 (the LFO's peak at -100%) turns every route off; 1 leaves them as they are");

            FeedbackStage quiet;
            quiet.prepare (48000.0);
            quiet.set ({});
            quiet.snapToSettings();
            quiet.beginSample (2.0f);
            check (! quiet.isActive (true) && quiet.getPitchAmount() == 0.0f && quiet.getDelayAmount() == 0.0f,
                   "a route at 0 stays 0, and with every route at 0 the stage stays off (skipped)");
        }
        {
            constexpr int n = 512;
            std::vector<float> lfo ((size_t) n);
            for (int i = 0; i < n; ++i)
                lfo[(size_t) i] = std::sin ((float) twoPi * (float) i / (float) n);
            Modulation modulation;
            modulation.prepare (48000.0, n);
            modulation.setLfoValuesForTesting (lfo.data());
            Modulation::Settings settings;
            modulation.setSettings (settings);
            const auto idle = modulation.render (n, {});
            settings.lfoFeedback = -1.0f;
            Modulation moving;
            moving.prepare (48000.0, n);
            moving.setLfoValuesForTesting (lfo.data());
            moving.setSettings (settings);   // the first settings after prepare(): no glide in
            const auto block = moving.render (n, {});
            bool exact = block.feedbackScale != nullptr;
            for (int i = 0; exact && i < n; ++i)
                exact = juce::approximatelyEqual (block.feedbackScale[i], juce::jmax (0.0f, 1.0f - lfo[(size_t) i]));
            check (idle.feedbackScale == nullptr, "at 0 the modulation builds no scale (the voices take v1.16's path)");
            check (exact, "at -100% the scale is 1 - LFO per sample: 0 at the LFO's peak, 2 at its trough");
        }
        const std::vector<Event> notes { noteOn (0.0, 45), noteOn (0.05, 64), noteOff (0.3, 45), noteOff (0.4, 64) };
        for (int source = 0; source < 4; ++source)
        {
            const Configure base = [source] (NeonSynthProcessor& p)
            {
                setParameter (p, "voiceCount", 16.0f);
                setParameter (p, "source", (float) source);
                setParameter (p, "waveform", 3.0f);
                setParameter (p, "foldMix", 50.0f);
                setParameter (p, "lfoRate", 7.0f);
            };
            const auto routesOff = render (base, notes, 0.5);
            const auto lfoOnRoutesOff = render ([base] (NeonSynthProcessor& p) { base (p); setParameter (p, "lfoFeedback", 100.0f); }, notes, 0.5);
            const auto lfoDownRoutesOff = render ([base] (NeonSynthProcessor& p) { base (p); setParameter (p, "lfoFeedback", -100.0f); }, notes, 0.5);
            const Configure withRoutes = [base] (NeonSynthProcessor& p) { base (p); setParameter (p, "fbDelay", 60.0f); setParameter (p, "fbPitch", 40.0f); };
            const auto routesOn = render (withRoutes, notes, 0.5);
            const auto lfoAtZero = render ([withRoutes] (NeonSynthProcessor& p) { withRoutes (p); setParameter (p, "lfoFeedback", 0.0f); setParameter (p, "lfoCutoff", 0.0f); }, notes, 0.5);
            const auto lfoMoving = render ([withRoutes] (NeonSynthProcessor& p) { withRoutes (p); setParameter (p, "lfoFeedback", 100.0f); }, notes, 0.5);
            const bool finite = std::all_of (lfoMoving.begin(), lfoMoving.end(), [] (float v) { return std::isfinite (v) && std::abs (v) <= 1.0f; });
            std::snprintf (what, sizeof (what), "%s: LFO FEEDBACK at +-100%% with every route at 0, and at 0 with routes on, render bit for bit as without it",
                           sourceNames[source]);
            check (identical (routesOff, lfoOnRoutesOff) && identical (routesOff, lfoDownRoutesOff) && identical (routesOn, lfoAtZero), what);
            std::snprintf (what, sizeof (what), "%s: at +100%% with DELAY and PITCH on it moves the sound, finite and under the ceiling", sourceNames[source]);
            check (! identical (routesOn, lfoMoving) && finite, what);
        }
    }

    //==========================================================================
    /** The base for the stress renders: a sawtooth (or the source), RES 100%, FOLD at DRIVE 10 and MIX 100%. */
    Configure stressBase (int source, const Route& route, float amount)
    {
        return [source, route, amount] (NeonSynthProcessor& p)
        {
            setParameter (p, "voiceCount", 16.0f);
            setParameter (p, "source", (float) source);
            setParameter (p, "waveform", 3.0f);
            setParameter (p, "filterRes", 100.0f);
            setParameter (p, "foldDrive", 10.0f);
            setParameter (p, "foldMix", 100.0f);
            setParameter (p, route.id, amount);
        };
    }

    double meanOfSecondHalf (const std::vector<float>& out)
    {
        double mean = 0.0;
        const auto from = out.size() / 2;
        for (size_t i = from; i < out.size(); ++i)
            mean += out[i];
        return mean / (double) (out.size() - from);
    }

    void stressTests()
    {
        std::printf ("\nNo NaN, no Inf, no DC: 10 s per route at full amount, RES 100%%, FOLD DRIVE 10 and MIX 100%%\n"
                     "(finite: a full-velocity chord, C2 C4 C6, deep in the soft clipper; DC: one C3 at velocity 100, so that\n"
                     "less of it is the clipper's own rectification of a lopsided wave)\n");
        char what[256];
        const std::vector<Event> chord { noteOn (0.0, 36), noteOn (0.0, 60), noteOn (0.0, 84) };
        const std::vector<Event> single { noteOn (0.0, 48, 100) };
        int finiteRenders = 0, dcRenders = 0, renders = 0;
        double worstDc = -1000.0, worstEngaged = 0.0;
        for (const double rate : { 44100.0, 48000.0, 96000.0, 192000.0 })
            for (int source = 0; source < 4; ++source)
                for (const auto& route : routes)
                    for (const float sign : { 1.0f, -1.0f })
                    {
                        const auto loud = render (stressBase (source, route, sign * route.full), chord, 10.0, rate, 512);
                        const auto one  = render (stressBase (source, route, sign * route.full), single, 10.0, rate, 512);
                        const bool finite = std::all_of (loud.begin(), loud.end(), [] (float v) { return std::isfinite (v); })
                                         && std::all_of (one.begin(), one.end(), [] (float v) { return std::isfinite (v); });
                        const double dc = db (std::abs (meanOfSecondHalf (one)));
                        const auto engaged = (double) std::count_if (one.begin(), one.end(), [] (float v) { return std::abs (v) > 0.50118723f; })
                                           / (double) one.size();
                        ++renders;
                        finiteRenders += finite ? 1 : 0;
                        dcRenders += dc < -60.0 ? 1 : 0;
                        worstDc = std::max (worstDc, dc);
                        worstEngaged = std::max (worstEngaged, engaged);
                        if (! finite || dc >= -60.0)
                        {
                            std::snprintf (what, sizeof (what), "%.1f kHz, %s, %s %+.0f%%: %s, DC %.1f dBFS (clipper engaged %.2f%%)",
                                           rate / 1000.0, sourceNames[source], route.name, (double) (sign * route.full),
                                           finite ? "finite" : "NOT FINITE", dc, 100.0 * engaged);
                            check (false, what);
                        }
                    }
        std::snprintf (what, sizeof (what), "every sample finite in %d of %d cases (4 rates x 4 sources x 3 routes x both signs, chord and single note)", finiteRenders, renders);
        check (finiteRenders == renders, what);
        std::snprintf (what, sizeof (what), "DC under -60 dBFS over the last 5 s in %d of %d cases (worst %.1f dBFS)", dcRenders, renders, worstDc);
        check (dcRenders == renders, what);
        // Not a gate: at RES 100% the self-oscillating filter is inside the loops, and DELAY +-98%
        // holds even one voice above the clipper's knee much of the time (the sustained-level gate
        // below is at the filter's defaults).
        std::printf ("  info  at RES 100%% the single note engages the clipper on up to %.1f%% of samples (the worst is DELAY +-98%%)\n",
                     100.0 * worstEngaged);
    }

    //==========================================================================
    void levelTests()
    {
        std::printf ("\nSustained level and release\n");
        char what[256];
        constexpr double rate = 48000.0;
        constexpr float knee = 0.50118723f, ceiling = 0.89125094f;   // the soft clipper's (NeonSynthProcessor.h)

        // Held: one sawtooth note at full velocity, the filter at its defaults (2 kHz low-pass),
        // FOLD at MIX 100% for its route, at three pitches.
        double worstEngaged = 0.0;
        float worstPeak = 0.0f;
        bool allUnder = true;
        for (const auto& route : routes)
            for (const float sign : { 1.0f, -1.0f })
                for (const int note : { 36, 60, 84 })
                {
                    const auto out = render ([&route, sign] (NeonSynthProcessor& p)
                                             {
                                                 setParameter (p, "waveform", 3.0f);
                                                 setParameter (p, "foldMix", 100.0f);
                                                 setParameter (p, route.id, sign * route.full);
                                             }, { noteOn (0.0, note) }, 3.0);
                    int engaged = 0;
                    float peak = 0.0f;
                    for (const float v : out)
                    {
                        engaged += std::abs (v) > knee ? 1 : 0;
                        peak = std::max (peak, std::abs (v));
                    }
                    const double share = (double) engaged / (double) out.size();
                    worstEngaged = std::max (worstEngaged, share);
                    worstPeak = std::max (worstPeak, peak);
                    if (share > 0.01 || peak >= ceiling)
                    {
                        allUnder = false;
                        std::snprintf (what, sizeof (what), "%s %+.0f%%, note %d: clipper engaged %.2f%%, peak %.1f dBFS",
                                       route.name, (double) (sign * route.full), note, 100.0 * share, db (peak));
                        check (false, what);
                    }
                }
        std::snprintf (what, sizeof (what), "key held, each route at +-full on notes 36, 60, 84: peak %.2f dBFS (ceiling -1), clipper engaged on at most %.2f%% of samples (1%%)",
                       db (worstPeak), 100.0 * worstEngaged);
        check (allUnder, what);

        // Released: the key up at 1 s, RELEASE 0.3 s; everything after 1 + 0.3 + 2 s exactly silent.
        // Each route at +-full on every source, and DELAY 98% also with RES 100% at 20 Hz's neighbourhood.
        double latest = 0.0;
        bool allEnded = true;
        for (int source = 0; source < 4; ++source)
            for (const auto& route : routes)
                for (const float sign : { 1.0f, -1.0f })
                    for (const bool resonant : { false, true })
                    {
                        const auto out = render ([&route, sign, source, resonant] (NeonSynthProcessor& p)
                                                 {
                                                     setParameter (p, "source", (float) source);
                                                     setParameter (p, "waveform", 3.0f);
                                                     setParameter (p, "foldMix", 100.0f);
                                                     setParameter (p, "release", 0.3f);
                                                     setParameter (p, "filterRes", resonant ? 100.0f : 0.0f);
                                                     setParameter (p, route.id, sign * route.full);
                                                 }, { noteOn (0.0, 24), noteOn (0.0, 36), noteOff (1.0, 24), noteOff (1.0, 36) }, 4.0, rate);
                        size_t last = 0;
                        for (size_t i = 0; i < out.size(); ++i)
                            if (out[i] != 0.0f)
                                last = i;
                        const double endsAfterRelease = (double) last / rate - 1.3;
                        latest = std::max (latest, endsAfterRelease);
                        if (endsAfterRelease > 2.0)
                        {
                            allEnded = false;
                            std::snprintf (what, sizeof (what), "%s, %s %+.0f%%%s: last sound %.2f s after the release ended",
                                           sourceNames[source], route.name, (double) (sign * route.full), resonant ? ", RES 100%" : "", endsAfterRelease);
                            check (false, what);
                        }
                    }
        std::snprintf (what, sizeof (what), "key released (C1 and C2, RELEASE 0.3 s), every source, route and sign, RES 0 and 100%%: silent at most %.2f s after the release (2 s)", latest);
        check (allEnded, what);

        // v1.15.0: the tail reported to the host covers the comb's ring. v1.14.0 reported RELEASE
        // and the 5 ms fade only, so a host trimming a render to it could cut the ringing off.
        std::snprintf (what, sizeof (what), "the longest ring measured (%.2f s) is within the bound the processor adds to its tail (%.2f s)",
                       latest, FeedbackStage::maxTailSeconds);
        check (latest <= FeedbackStage::maxTailSeconds, what);
        NeonSynthProcessor tail;
        const double plain = tail.getTailLengthSeconds();
        if (auto* delay = tail.getAPVTS().getParameter ("fbDelay"))
            delay->setValueNotifyingHost (delay->convertTo0to1 (60.0f));
        const double withComb = tail.getTailLengthSeconds();
        std::snprintf (what, sizeof (what), "the reported tail grows by the comb's bound while -> DELAY is on (%.3f s -> %.3f s)", plain, withComb);
        check (std::abs (withComb - plain - FeedbackStage::maxTailSeconds) < 1e-6, what);
    }

    //==========================================================================
    /** |X (hz)| of x, a plain DFT at one frequency. */
    double magnitudeAt (const std::vector<float>& x, size_t from, size_t to, double hz, double rate)
    {
        double re = 0.0, im = 0.0;
        const double w = twoPi * hz / rate;
        // Rotating phasor in double: one complex multiply per sample.
        const double c = std::cos (w), s = std::sin (w);
        double pr = 1.0, pi = 0.0;
        for (size_t i = from; i < to; ++i)
        {
            re += (double) x[i] * pr;
            im -= (double) x[i] * pi;
            const double nr = pr * c - pi * s;
            pi = pr * s + pi * c;
            pr = nr;
        }
        return std::sqrt (re * re + im * im);
    }

    /** The frequency of the largest peak of x[from..to) within +-40 cents of `expected`, to about 0.1 cent. */
    double peakNear (const std::vector<float>& x, size_t from, size_t to, double expected, double rate)
    {
        double best = expected, bestLevel = -1.0;
        for (double cents = -40.0; cents <= 40.0; cents += 1.0)
        {
            const double hz = expected * std::exp2 (cents / 1200.0);
            const double level = magnitudeAt (x, from, to, hz, rate);
            if (level > bestLevel)
            {
                bestLevel = level;
                best = cents;
            }
        }
        // Refine: golden-section search over +-1 cent around the best grid point.
        double a = best - 1.0, b = best + 1.0;
        const double g = 0.6180339887;
        for (int k = 0; k < 30; ++k)
        {
            const double c1 = b - g * (b - a), c2 = a + g * (b - a);
            if (magnitudeAt (x, from, to, expected * std::exp2 (c1 / 1200.0), rate) > magnitudeAt (x, from, to, expected * std::exp2 (c2 / 1200.0), rate))
                b = c2;
            else
                a = c1;
        }
        return 0.5 * (a + b);   // cents from expected
    }

    void tuningTests()
    {
        std::printf ("\nComb tuning: a 5 ms sawtooth burst (DECAY 5 ms, SUSTAIN 0), the comb ringing on after it;\n"
                     "the low-pass on at CUTOFF 12 kHz (so its phase correction is in the loop, but it does not damp\n"
                     "the ring away); the largest peak within 40 cents of the expected one, over the first 1.5 s of the ring\n");
        char what[256];
        constexpr double rate = 48000.0;
        double worst = 0.0;
        int measured = 0;
        bool allWithin = true;
        for (const float tune : { 1.0f, 2.0f, 0.5f })
            for (const float amount : { 95.0f, -95.0f })
                for (int note = 36; note <= 96; note += 6)
                {
                    const double f0 = juce::MidiMessage::getMidiNoteInHertz (note);
                    const double expected = f0 / (double) tune * (amount < 0.0f ? 0.5 : 1.0);
                    if (expected < 20.0)
                        continue;   // below 20 Hz the DC blockers' slope (10 Hz) leans the peak; nothing to hear there
                    const auto out = render ([tune, amount] (NeonSynthProcessor& p)
                                             {
                                                 setParameter (p, "waveform", 3.0f);
                                                 setParameter (p, "attack", 0.0f);
                                                 setParameter (p, "decay", 0.005f);
                                                 setParameter (p, "sustain", 0.0f);
                                                 setParameter (p, "release", 0.005f);
                                                 setParameter (p, "fbDelay", amount);
                                                 setParameter (p, "fbTune", tune);
                                                 setParameter (p, "cutoff", 12000.0f);
                                             }, { noteOn (0.0, note) }, 1.6, rate);
                    const auto from = (size_t) (0.02 * rate), to = (size_t) (1.52 * rate);
                    const double cents = peakNear (out, from, to, expected, rate);
                    worst = std::max (worst, std::abs (cents));
                    ++measured;
                    if (std::abs (cents) > 5.0)
                    {
                        allWithin = false;
                        std::snprintf (what, sizeof (what), "MIDI %d, TUNE %.2f, DELAY %+.0f%%: peak %+.2f cents from %.2f Hz", note, (double) tune, (double) amount, cents, expected);
                        check (false, what);
                    }
                }
        std::snprintf (what, sizeof (what), "%d cases (MIDI 36-96 every 6, TUNE 1, 2 and 0.5, DELAY +-95%%; peaks from 20 Hz up): worst peak %.2f cents from f0 / TUNE (or half it) (5 cents)",
                       measured, worst);
        check (allWithin && measured > 40, what);
    }

    //==========================================================================
    void zipperTests()
    {
        std::printf ("\nZipper: each amount and TUNE turned while a note sounds (A3 sawtooth, FOLD MIX 100%%)\n");
        char what[256];
        struct Case { const char* id; float low, high; const char* also; float alsoValue; };
        for (const auto& c : { Case { "fbPitch", 0.0f, 100.0f, nullptr, 0.0f }, Case { "fbPitch", -100.0f, 100.0f, nullptr, 0.0f },
                               Case { "fbFold", 0.0f, 100.0f, nullptr, 0.0f }, Case { "fbFold", -100.0f, 100.0f, nullptr, 0.0f },
                               Case { "fbDelay", 0.0f, 98.0f, nullptr, 0.0f }, Case { "fbDelay", -98.0f, 98.0f, nullptr, 0.0f },
                               Case { "fbTune", 0.5f, 2.0f, "fbDelay", 70.0f } })
        {
            const auto settle = [c] (float value)
            {
                return [c, value] (NeonSynthProcessor& p)
                {
                    setParameter (p, "voiceCount", 1.0f);
                    setParameter (p, "waveform", 3.0f);
                    setParameter (p, "foldMix", 100.0f);
                    if (c.also != nullptr)
                        setParameter (p, c.also, c.alsoValue);
                    setParameter (p, c.id, value);
                };
            };
            const float steadyLow  = largestStep (render (settle (c.low),  { noteOn (0.0, 57) }, 0.5), 0.1, 0.5);
            const float steadyHigh = largestStep (render (settle (c.high), { noteOn (0.0, 57) }, 0.5), 0.1, 0.5);
            // The turns stop at the midpoint too (0 for the +-100% sweeps): its steady step counts as well.
            const float middle = 0.5f * (c.low + c.high);
            const float steadyMiddle = largestStep (render (settle (middle), { noteOn (0.0, 57) }, 0.5), 0.1, 0.5);
            const float limit = 1.1f * std::max ({ steadyLow, steadyHigh, steadyMiddle });
            const auto turned = render (settle (c.low),
                                        { noteOn (0.0, 57), change (0.1, c.id, c.high), change (0.2, c.id, c.low),
                                          change (0.3, c.id, middle), change (0.35, c.id, c.high), change (0.45, c.id, c.low) }, 0.6, 48000.0, 64);
            std::snprintf (what, sizeof (what), "%s %.2f <-> %.2f turned while a note sounds: largest step %.4f (steady: %.4f, %.4f, middle %.4f)",
                           c.id, (double) c.low, (double) c.high, largestStep (turned, 0.05, 0.6), steadyLow, steadyHigh, steadyMiddle);
            check (largestStep (turned, 0.05, 0.6) <= limit, what);
        }
    }

    //==========================================================================
    // Aliasing, measured as OscillatorTests does: the energy away from the harmonics.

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
            const double a = -twoPi / (double) len;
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

    double aliasingDb (const std::vector<float>& x, size_t from, size_t n, double hz, double rate)
    {
        std::vector<double> re (n), im (n, 0.0);
        for (size_t i = 0; i < n; ++i)
        {
            const double p = twoPi * (double) i / (double) (n - 1);
            re[i] = x[from + i] * (0.35875 - 0.48829 * std::cos (p) + 0.14128 * std::cos (2 * p) - 0.01168 * std::cos (3 * p));
        }
        fft (re, im);
        double total = 0.0, off = 0.0;
        for (size_t k = 1; k < n / 2; ++k)
        {
            const double e = re[k] * re[k] + im[k] * im[k], f = (double) k * rate / (double) n;
            const double h = f / hz, nearest = std::round (h);
            total += e;
            if (nearest < 1.0 || std::abs (h - nearest) * hz > 6.0 * rate / (double) n)
                off += e;
        }
        return 10.0 * std::log10 (off / total);
    }

    void aliasingTests()
    {
        std::printf ("\n-> PITCH's aliasing at MIDI 96 and 48 (48 kHz, velocity 100, filter off; energy away from the\n"
                     "harmonics, as OscillatorTests measures it), against v1.13's FM at the same peak deviation\n");
        char what[256];
        constexpr double rate = 48000.0;
        constexpr size_t n = 1 << 15;
        // The tap of a velocity-100 note reaches 0.197: the route reads tanh (0.197 / 0.25) = 0.66,
        // so the peak deviation is 0.66 x pi x the amount (radians), which FM's INDEX is.
        const double shaped = std::tanh (100.0 / 127.0);
        for (const int note : { 96, 48 })
            for (const int waveform : { 0, 3 })
                for (const float amount : { 25.0f, 50.0f, 75.0f, 100.0f })
                {
                    const auto with = [waveform] (const char* id, float value)
                    {
                        return [waveform, id, value] (NeonSynthProcessor& p)
                        {
                            setParameter (p, "waveform", (float) waveform);
                            setParameter (p, "filterEnabled", 0.0f);
                            setParameter (p, id, value);
                        };
                    };
                    const double hz = juce::MidiMessage::getMidiNoteInHertz (note);
                    const auto fed = render (with ("fbPitch", amount), { noteOn (0.0, note, 100) }, 1.0, rate);
                    const float index = (float) (shaped * juce::MathConstants<double>::pi * amount * 0.01);
                    const auto fm  = render (with ("fmIndex", index), { noteOn (0.0, note, 100) }, 1.0, rate);
                    const size_t from = (size_t) (0.2 * rate);
                    const double a1 = aliasingDb (fed, from, n, hz, rate), a2 = aliasingDb (fm, from, n, hz, rate);
                    std::snprintf (what, sizeof (what), "%s, MIDI %d, -> PITCH %3.0f%%: %6.1f dB; FM at INDEX %.2f: %6.1f dB (no worse than FM + 3 dB)",
                                   waveform == 0 ? "sine    " : "sawtooth", note, (double) amount, a1, (double) index, a2);
                    check (a1 < a2 + 3.0, what);
                }
    }

    //==========================================================================
    /** v1.18.3: the comb after the key. */
    void tailTests()
    {
        std::printf ("\nThe comb after the key is released\n");
        char what[256];
        constexpr double rate = 48000.0;
        const auto peakDb = [] (const std::vector<float>& x, double from, double to)
        {
            float most = 0.0f;
            for (auto i = (size_t) (from * rate); i < std::min (x.size(), (size_t) (to * rate)); ++i)
                most = std::max (most, std::abs (x[i]));
            return db (most);
        };
        const auto comb = [] (float amount, float sustain, float decay)
        {
            return [=] (NeonSynthProcessor& p)
            {
                setParameter (p, "waveform", 3.0f);
                setParameter (p, "filterEnabled", 0.0f);
                setParameter (p, "attack", 0.001f);
                setParameter (p, "decay", decay);
                setParameter (p, "sustain", sustain);
                setParameter (p, "release", 0.001f);
                setParameter (p, "fbDelay", amount);
            };
        };

        // Its fundamental, the slowest partial, falls 60 dB a second on top of the comb's own loss per
        // trip. Until v1.18.2 the fade was multiplied in again on every trip.
        for (const int note : { 36, 48, 60 })
        {
            const double hz = juce::MidiMessage::getMidiNoteInHertz (note);
            const auto x = render (comb (98.0f, 1.0f, 0.1f), { noteOn (0.0, note), noteOff (0.3, note) }, 1.5, rate);
            const auto window = (size_t) (std::ceil (0.05 * hz) / hz * rate);
            const auto levelAt = [&] (double t) { const auto from = (size_t) (t * rate); return db (magnitudeAt (x, from, from + window, hz, rate)); };
            const double measured = (levelAt (0.35) - levelAt (0.65)) / 0.3;
            const double own = -db (0.98) * hz;   // the comb's own loss, dB a second
            std::snprintf (what, sizeof (what), "MIDI %d at 98%%: the ring falls %.0f dB a second; 60 and the comb's own %.0f make %.0f (within 15%%)",
                           note, measured, own, 60.0 + own);
            check (std::abs (measured - 60.0 - own) < 0.15 * (60.0 + own), what);
        }

        // SUSTAIN 0: the envelope is over before the key is up. The ring goes on from there, with no step.
        for (const double up : { 0.15, 0.4 })
        {
            const auto held  = render (comb (95.0f, 0.0f, 0.04f), { noteOn (0.0, 48) }, 1.0, rate);
            const auto short_ = render (comb (95.0f, 0.0f, 0.04f), { noteOn (0.0, 48), noteOff (up, 48) }, 1.0, rate);
            const double before = peakDb (short_, up - 0.02, up), after = peakDb (short_, up + 0.02, up + 0.04), heldAfter = peakDb (held, up + 0.02, up + 0.04);
            const float step = largestStep (short_, up - 0.0005, up + 0.002), own = largestStep (held, up - 0.02, up + 0.002);
            std::snprintf (what, sizeof (what), "SUSTAIN 0, key up at %.2f s: the comb rings on (%.1f dBFS, then %.1f; held %.1f), largest step %.4f (its own %.4f)",
                           up, before, after, heldAfter, step, own);
            check (after > heldAfter - 4.0 && after < heldAfter + 0.1 && step <= 1.05f * own, what);
        }

        // A new note on a voice whose comb still rings: the old ring fades out over 2 ms where it is.
        double worst = 0.0;
        for (const float width : { 0.0f, 1.0f })
            for (const int next : { 36, 41, 60, 84, 96 })
            {
                const auto configure = [&comb, width] (NeonSynthProcessor& p)
                {
                    comb (98.0f, 1.0f, 0.1f) (p);
                    setParameter (p, "voiceCount", 1.0f);
                    setParameter (p, "width", width);
                };
                // The new note attacks over 5 s, so what steps is the old ring.
                const auto ref = render (configure, { noteOn (0.0, 48), noteOff (0.3, 48), change (0.31, "attack", 5.0f) }, 0.5, rate);
                for (const double at : { 0.33, 0.332, 0.334, 0.336 })   // at different points of the ring's 7.6 ms period
                {
                    const auto x = render (configure, { noteOn (0.0, 48), noteOff (0.3, 48), change (0.31, "attack", 5.0f), noteOn (at, next) }, 0.5, rate);
                    worst = std::max (worst, (double) (largestStep (x, at - 0.0005, at + 0.01) / largestStep (ref, 0.32, 0.345)));
                }
            }
        std::snprintf (what, sizeof (what), "a new note on the ringing voice: largest step %.2f x the ring's own (under 1.25)", worst);
        check (worst < 1.25, what);
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;   // the processor's message-thread parts

    const bool quick = argc > 1 && std::strcmp (argv[1], "--quick") == 0;   // skips the 10 s stress renders
    stageTests();
    identityTests();
    lfoTests();
    if (! quick)
        stressTests();
    levelTests();
    tailTests();
    tuningTests();
    zipperTests();
    aliasingTests();

    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "SOME TESTS FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
