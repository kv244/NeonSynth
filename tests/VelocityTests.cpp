// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    The velocity response of v1.16.1 (NeonSynthVoice::applyVelocity and the amp's level).

    Through the processor, sine, filter off, width 0, sustain 1, one held note:
      - VEL -> AMP: at 100% the loudness is the velocity (the peak ratio of two velocities is
        their ratio, as v1.15); at 0% every note is equally loud (exactly); at 50% the level is
        (1 - s) + s x velocity, so the ratio is that line's;
      - with the amp at 0% and every other velocity amount at 0, velocity leaves the sound alone:
        two velocities render the same samples (bit for bit);
      - each timbre route at 0 does nothing (the same test), and at a non-zero amount the two
        velocities differ: FM INDEX (from an index of 0), FOLD DRIVE, PITCH AMOUNT (from an
        AMOUNT of 0, so the velocity starts the pitch envelope by itself);
      - the feedback routes: a route at 0 stays off at any FEEDBACK, and at full velocity with
        FEEDBACK -100% each route is off (factor 1 - 1 = 0), bit for bit;
      - the knobs at their extremes (every amount at its limit, velocity 127): finite, and
        within the soft clipper's ceiling.
    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target VelocityTests
    Run the resulting VelocityTests executable; it exits non-zero on failure.
*/
#include "plugin/NeonSynthProcessor.h"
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

    void setParameter (juce::AudioProcessor& p, const juce::String& id, float value)
    {
        for (auto* param : p.getParameters())
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (param); ranged != nullptr && ranged->getParameterID() == id)
                ranged->setValueNotifyingHost (ranged->convertTo0to1 (value));
    }

    using Configure = std::function<void (NeonSynthProcessor&)>;

    /** The left channel of `seconds` through a fresh processor: one held note at `velocity`, a
        sine, the filter off, width 0, sustain 1, a 1 ms attack, then `configure`. */
    std::vector<float> render (const Configure& configure, int velocity, double seconds = 0.6, int note = 60)
    {
        constexpr int blockSize = 64;
        auto p = std::make_unique<NeonSynthProcessor>();
        setParameter (*p, "waveform", 0.0f);
        setParameter (*p, "filterEnabled", 0.0f);
        setParameter (*p, "width", 0.0f);
        setParameter (*p, "sustain", 1.0f);
        setParameter (*p, "attack", 0.001f);
        configure (*p);
        p->setRateAndBufferSizeDetails (rate, blockSize);
        p->prepareToPlay (rate, blockSize);

        std::vector<float> audio;
        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi;
        midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) velocity), 0);
        const auto total = (juce::int64) (seconds * rate);
        for (juce::int64 start = 0; start < total; start += blockSize)
        {
            p->processBlock (buffer, midi);
            midi.clear();
            audio.insert (audio.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + blockSize);
        }
        p->releaseResources();
        audio.resize ((size_t) total);
        return audio;
    }

    float peak (const std::vector<float>& x, double fromSeconds, double toSeconds)
    {
        float m = 0.0f;
        for (auto i = (size_t) (fromSeconds * rate); i < (size_t) (toSeconds * rate) && i < x.size(); ++i)
            m = std::max (m, std::abs (x[i]));
        return m;
    }

    bool identical (const std::vector<float>& a, const std::vector<float>& b)
    {
        return a.size() == b.size() && std::memcmp (a.data(), b.data(), a.size() * sizeof (float)) == 0;
    }

    float largestDifference (const std::vector<float>& a, const std::vector<float>& b)
    {
        float m = 0.0f;
        for (size_t i = 0; i < std::min (a.size(), b.size()); ++i)
            m = std::max (m, std::abs (a[i] - b[i]));
        return m;
    }

    int zeroCrossings (const std::vector<float>& x, double fromSeconds, double toSeconds)
    {
        int n = 0;
        for (auto i = (size_t) (fromSeconds * rate) + 1; i < (size_t) (toSeconds * rate) && i < x.size(); ++i)
            if ((x[i - 1] < 0.0f) != (x[i] < 0.0f))
                ++n;
        return n;
    }

    bool allFiniteAndBounded (const std::vector<float>& x, float bound)
    {
        for (const float s : x)
            if (! std::isfinite (s) || std::abs (s) > bound)
                return false;
        return true;
    }

    void ampTests()
    {
        std::printf ("VEL -> AMP\n");
        const auto at = [] (float percent) { return [percent] (NeonSynthProcessor& p) { setParameter (p, "ampVel", percent); }; };

        const float full20  = peak (render (at (100.0f), 20), 0.3, 0.5);
        const float full127 = peak (render (at (100.0f), 127), 0.3, 0.5);
        const float ratio = full20 / full127;
        check (std::abs (ratio - 20.0f / 127.0f) < 1.0e-3f * (20.0f / 127.0f) + 1.0e-6f,
               "100%: the loudness is the velocity (peak of 20 over peak of 127 is 20/127)");

        const float zero20  = peak (render (at (0.0f), 20), 0.3, 0.5);
        const float zero127 = peak (render (at (0.0f), 127), 0.3, 0.5);
        check (zero20 == zero127 && zero20 > 0.0f, "0%: every velocity is equally loud (equal peaks, bit for bit)");

        const float half20  = peak (render (at (50.0f), 20), 0.3, 0.5);
        const float half127 = peak (render (at (50.0f), 127), 0.3, 0.5);
        const float expected = (0.5f + 0.5f * 20.0f / 127.0f);   // (1 - s) + s x velocity, s = 0.5, against 1 at 127
        check (std::abs (half20 / half127 - expected) < 2.0e-3f,
               "50%: the level is 0.5 + 0.5 x velocity (the ratio of the two peaks is that line's)");
    }

    void timbreTests()
    {
        std::printf ("VEL -> FM INDEX, FOLD DRIVE, PITCH AMOUNT, and velocity at 0\n");

        // The amp at 0% makes the loudness the same, so any difference between two velocities is timbre.
        const auto quiet = [] (NeonSynthProcessor& p) { setParameter (p, "ampVel", 0.0f); };
        check (identical (render (quiet, 20), render (quiet, 127)),
               "every route at 0 and the amp at 0%: velocity 20 and velocity 127 render the same samples");

        const auto fm = [&] (float amount) { return [amount] (NeonSynthProcessor& p) { setParameter (p, "ampVel", 0.0f); setParameter (p, "fmVel", amount); }; };
        check (largestDifference (render (fm (4.0f), 20), render (fm (4.0f), 127)) > 0.01f,
               "FM INDEX: at +4 radians a velocity of 127 changes the timbre (differs from 20 by over 0.01)");
        check (! identical (render (fm (4.0f), 127), render (fm (0.0f), 127)),
               "FM INDEX: from a knob of 0, a velocity of 127 at +4 still gives FM (differs from none)");
        const auto fmTop = render (fm (10.0f), 127);
        check (allFiniteAndBounded (fmTop, 1.0f) && allFiniteAndBounded (render (fm (-10.0f), 127), 1.0f),
               "FM INDEX at +-10 radians (clamped to 0..10): finite and within the soft clipper's ceiling");

        const auto fold = [] (float amount) { return [amount] (NeonSynthProcessor& p) { setParameter (p, "ampVel", 0.0f); setParameter (p, "foldMix", 100.0f); setParameter (p, "foldVel", amount); }; };
        check (identical (render (fold (0.0f), 20), render (fold (0.0f), 127)),
               "FOLD DRIVE: at 0 with FOLD on, velocity leaves the fold alone");
        check (largestDifference (render (fold (6.0f), 20), render (fold (6.0f), 127)) > 0.01f,
               "FOLD DRIVE: at +6 the fold's drive follows the velocity (127 differs from 20)");
        check (allFiniteAndBounded (render (fold (-9.0f), 127), 1.0f), "FOLD DRIVE at -9 (drive clamped to 1): finite and bounded");

        const auto pitch = [] (float semitones) { return [semitones] (NeonSynthProcessor& p) { setParameter (p, "ampVel", 0.0f); setParameter (p, "pitchVel", semitones); }; };
        check (identical (render (pitch (0.0f), 20), render (pitch (0.0f), 127)),
               "PITCH AMOUNT: at 0 velocity leaves the pitch alone");
        // The first 20 ms: at +24 semitones and full velocity the pitch starts an octave up.
        const int crossingsSoft = zeroCrossings (render (pitch (24.0f), 20), 0.0, 0.02);
        const int crossingsHard = zeroCrossings (render (pitch (24.0f), 127), 0.0, 0.02);
        char what[160];
        std::snprintf (what, sizeof (what), "PITCH AMOUNT: +24 semitones at full velocity starts the pitch higher than at 20 (%d against %d zero crossings in 20 ms)",
                       crossingsHard, crossingsSoft);
        check (crossingsHard > crossingsSoft * 3 / 2 , what);
        check (allFiniteAndBounded (render (pitch (-48.0f), 127), 1.0f) && allFiniteAndBounded (render (pitch (48.0f), 127), 1.0f),
               "PITCH AMOUNT at +-48 semitones: finite and bounded");
    }

    void feedbackTests()
    {
        std::printf ("VEL -> FEEDBACK\n");
        const auto route = [] (float delay, float velocityFeedback) {
            return [delay, velocityFeedback] (NeonSynthProcessor& p) { setParameter (p, "ampVel", 0.0f); setParameter (p, "fbDelay", delay); setParameter (p, "feedbackVel", velocityFeedback); };
        };
        check (identical (render (route (0.0f, 100.0f), 127), render (route (0.0f, 0.0f), 127)),
               "a route at 0 stays off at FEEDBACK +100% (bit for bit against FEEDBACK 0)");
        check (identical (render (route (50.0f, -100.0f), 127), render (route (0.0f, 0.0f), 127)),
               "DELAY at 50% with FEEDBACK -100% at full velocity is off (factor 0): bit for bit against no route");
        check (! identical (render (route (50.0f, -100.0f), 20), render (route (0.0f, 0.0f), 20)),
               "DELAY at 50% with FEEDBACK -100% at velocity 20 still rings (the factor is 0.84)");
        check (allFiniteAndBounded (render (route (98.0f, 100.0f), 127), 1.0f), "DELAY at 98% with FEEDBACK +100% at full velocity: finite and bounded");
    }

    void extremeTests()
    {
        std::printf ("Extremes\n");
        const auto everything = [] (NeonSynthProcessor& p)
        {
            setParameter (p, "ampVel", 100.0f);
            setParameter (p, "fmVel", 10.0f);
            setParameter (p, "fmIndex", 10.0f);
            setParameter (p, "foldMix", 100.0f);
            setParameter (p, "foldVel", 9.0f);
            setParameter (p, "pitchVel", 48.0f);
            setParameter (p, "pitchEnvDecay", 5000.0f);
            setParameter (p, "fbPitch", 100.0f);
            setParameter (p, "fbFold", 100.0f);
            setParameter (p, "fbDelay", 98.0f);
            setParameter (p, "feedbackVel", 100.0f);
        };
        check (allFiniteAndBounded (render (everything, 127, 1.0), 1.0f), "every velocity amount at its limit, velocity 127: finite and within +-1");
    }
}

int main()
{
    std::printf ("VelocityTests (v1.16.1)\n");
    ampTests();
    timbreTests();
    feedbackTests();
    extremeTests();
    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
