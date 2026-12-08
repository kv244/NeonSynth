// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

/*
    The pitch envelope of v1.15.0 (dsp/PitchEnvelope.h and its use in NeonSynthVoice.h).

    The envelope alone:
      - AMOUNT 0 never starts it (the voice then runs v1.14's code);
      - it starts on exactly 2^(AMOUNT / 12), its points every 8 samples follow the model
        AMOUNT x exp (-t / tau), tau = DECAY / ln 1000, and in between it stays within the
        file comment's figures of the model;
      - it ends on a ratio of exactly 1, when the offset has fallen under a hundredth of a cent;
      - ratioAhead() (the grains' read-ahead) gives what advance() then gives;
      - AMOUNT and DECAY are clamped to their ranges.
    Through the voice, on each of the four sources (Oscillator, Sample, Granular, Random):
      - the measured pitch at the note's start is within 5 cents of note + AMOUNT (+-12, +-48),
        and within 5 cents of the note once DECAY has passed.
      The pitch is measured by warping the output's time axis by the model's own phase (so a
      tone that follows the model becomes a steady one at the note's frequency) and finding
      the period of the result by autocorrelation: the period's error in cents is how far the
      pitch is from the model. At the start the model runs at DECAY 5 s, so a 30 ms window is
      the first 0.04 tau; after DECAY the warp is the note's own steady phase.
      Granular plays one 500 ms grain at a time: overlapping grains start at their own phases,
      and their sum's phase wanders as they fade in and out, which would read as pitch.
    The legato rules:
      - LEGATO (Voices 1) and a sequencer SLIDE step carry the drop on (within 5 cents of the
        running envelope, nowhere near a restarted one); a plain new note restarts it.
    Through the processor:
      - AMOUNT 0 with DECAY moved: bit-identical to the untouched defaults on every source
        (that the defaults render as v1.14.0 did is tests/compare_versions.py's job);
      - AMOUNT turned while a note sounds changes nothing until the next note (bit for bit);
      - no click on retrigger: retriggering a sine voice (AMOUNT +24 and -24) never steps the
        output more than RingFmTests' threshold, 1.1 x the largest step of a steady tone at
        the highest pitch the drop reaches;
      - finite, and under the soft clipper's ceiling, at 44.1, 48, 96 and 192 kHz, every
        source, AMOUNT +-48, DECAY 1 ms and 5 s, notes retriggered.

    Build with CMake:  cmake -B build -DJUCE_DIR=... -DNEONSYNTH_BUILD_TESTS=ON
                       cmake --build build --target PitchEnvelopeTests
    Run the resulting PitchEnvelopeTests executable; it exits non-zero on failure.
*/
#include "plugin/NeonSynthProcessor.h"
#include "plugin/PlayingSynthesiser.h"   // the voice, and a synth of its own for LEGATO
#include "dsp/PitchEnvelope.h"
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
    constexpr double centsTolerance = 5.0;   // the brief's gate for every pitch measured here

    double cents (double ratio)        { return 1200.0 * std::log2 (ratio); }
    double midiHz (double note)        { return 440.0 * std::pow (2.0, (note - 69.0) / 12.0); }

    PitchEnvelopeSettings settings (float amount, float decaySeconds)
    {
        PitchEnvelopeSettings s;
        s.amountSemitones = amount;
        s.decaySeconds = decaySeconds;
        return s;
    }

    /** The model's ratio `n` samples after the note started. */
    double modelRatio (const PitchEnvelopeSettings& s, juce::int64 n, double sampleRate = rate)
    {
        return std::exp2 (PitchEnvelope::offsetAt (s, (double) n / sampleRate) / 12.0);
    }

    //==========================================================================
    void envelopeTests()
    {
        std::printf ("The envelope alone\n");
        char what[256];

        {
            PitchEnvelope e;
            e.prepare (rate);
            e.start (settings (0.0f, 0.5f));
            check (! e.isActive() && e.ratio() == 1.0f, "AMOUNT 0: it never starts (ratio 1, inactive: the voice runs v1.14's code)");
            e.start (settings (12.0f, 0.5f));
            e.start (settings (0.0f, 0.5f));
            check (! e.isActive() && e.ratio() == 1.0f, "a note at AMOUNT 0 ends one still running");
            e.start (settings (7.0f, 0.5f));
            e.reset();
            check (! e.isActive() && e.ratio() == 1.0f && e.ratioAhead (100) == 1.0f, "reset() ends it");
            e.prepare (0.0f);   // a nonsense rate keeps the last one
            e.start (settings (12.0f, 0.1f));
            for (int n = 0; n < 4800; ++n)
                e.advance();
            const double at = cents (e.ratio()) / 100.0;
            std::snprintf (what, sizeof (what), "prepare (0) keeps the last rate (12 semitones, 100 ms: %.4f semitones left after 100 ms, expected 0.012)", at);
            check (std::abs (at - 0.012) < 1.0e-4, what);
        }

        for (const double sampleRate : { 44100.0, 192000.0 })
            for (const float amount : { 48.0f, -48.0f, 12.0f, -0.5f })
                for (const float decay : { 0.01f, 0.1f, 1.0f })
                {
                    const auto s = settings (amount, decay);
                    PitchEnvelope e;
                    e.prepare (sampleRate);
                    e.start (s);
                    const bool startsExactly = e.ratio() == std::exp2 (amount / 12.0f);

                    double worstPoint = 0.0, worstBetween = 0.0;
                    juce::int64 n = 0;
                    const auto limit = (juce::int64) (10.0 * sampleRate);
                    for (; e.isActive() && n < limit; ++n)
                    {
                        const double error = std::abs (cents (e.ratio() / modelRatio (s, n, sampleRate)));
                        (n % PitchEnvelope::updateInterval == 0 ? worstPoint : worstBetween)
                            = std::max (n % PitchEnvelope::updateInterval == 0 ? worstPoint : worstBetween, error);
                        e.advance();
                    }
                    // It ends where the offset first falls under endSemitones, rounded up to a point.
                    const double tau = (double) decay / std::log (PitchEnvelope::decayRange);
                    const double endsAt = tau * sampleRate * std::log (std::abs (amount) / PitchEnvelope::endSemitones);
                    // The model's own figures (the file comment): 0.1 cent at 100 ms, 9 at 10 ms (44.1 kHz).
                    const double betweenLimit = decay >= 1.0f ? 0.01 : decay >= 0.1f ? 0.1 : 9.0;
                    std::snprintf (what, sizeof (what),
                                   "%.1f kHz, %+5.1f semitones, DECAY %4.0f ms: starts on 2^(AMOUNT/12) (%s), points within %.4f cents, "
                                   "between within %.3f (under %.2f), ends at sample %lld on exactly 1 (model: %.0f)",
                                   sampleRate / 1000.0, amount, decay * 1000.0, startsExactly ? "yes" : "NO", worstPoint, worstBetween,
                                   betweenLimit, (long long) n, endsAt);
                    check (startsExactly && worstPoint < 0.01 && worstBetween < betweenLimit && ! e.isActive() && e.ratio() == 1.0f
                             && std::abs ((double) n - endsAt) <= 2.0 * PitchEnvelope::updateInterval, what);
                }

        // ratioAhead() from several points of a drop, against what advance() then gives.
        {
            double worst = 0.0;
            for (const float decay : { 0.002f, 0.1f })
                for (const int from : { 0, 3, 8, 77, 160, 300 })
                {
                    PitchEnvelope e;
                    e.prepare (rate);
                    e.start (settings (-30.0f, decay));
                    for (int n = 0; n < from; ++n)
                        e.advance();
                    std::vector<float> ahead (400);
                    for (int k = 0; k < (int) ahead.size(); ++k)
                        ahead[(size_t) k] = e.ratioAhead (k);
                    for (int k = 0; k < (int) ahead.size(); ++k)
                    {
                        worst = std::max (worst, std::abs (cents ((double) ahead[(size_t) k] / (double) e.ratio())));
                        e.advance();
                    }
                }
            std::snprintf (what, sizeof (what), "ratioAhead (k) is what advance() gives k samples later (worst %.5f cents, from several points, past the end too)", worst);
            check (worst < 0.01, what);
        }

        {
            PitchEnvelope a, b;
            a.prepare (rate);
            b.prepare (rate);
            a.start (settings (100.0f, 0.0f));
            b.start (settings (48.0f, PitchEnvelopeSettings::minDecaySeconds));
            bool same = a.ratio() == b.ratio();
            for (int n = 0; n < 200; ++n, a.advance(), b.advance())
                same = same && a.ratio() == b.ratio() && a.isActive() == b.isActive();
            check (same, "AMOUNT 100 and DECAY 0 play as +48 and 1 ms");
            const auto c = PitchEnvelope::clamped (settings (-60.0f, 9.0f));
            check (c.amountSemitones == -48.0f && c.decaySeconds == PitchEnvelopeSettings::maxDecaySeconds, "-60 and 9 s clamp to -48 and 5 s");
        }
    }

    //==========================================================================
    // Measuring the pitch.

    /**
        How far `x` (from sample `from`, `seconds` long) is from following `ratioAt` (the pitch
        ratio to `noteHz` at each sample), in cents: the samples are re-read at 64 points per
        cycle of the expected phase, and the period of the result is found by autocorrelation.
        For a tone following ratioAt exactly the period is 64 points: 0 cents.
    */
    double centsFromModel (const std::vector<float>& x, size_t from, double seconds, double noteHz,
                           const std::function<double (juce::int64)>& ratioAt, double sampleRate = rate)
    {
        constexpr int pointsPerCycle = 64;
        const auto length = (size_t) (seconds * sampleRate);
        std::vector<double> cycles (length + 1, 0.0);   // the model's phase, in cycles, at each sample
        for (size_t i = 0; i < length; ++i)
            cycles[i + 1] = cycles[i] + noteHz * ratioAt ((juce::int64) from + (juce::int64) i) / sampleRate;

        std::vector<double> warped;
        size_t i = 0;
        for (double u = 0.0; u < cycles[length]; u += 1.0 / pointsPerCycle)
        {
            while (i + 1 < length && cycles[i + 1] <= u)
                ++i;
            const double t = (u - cycles[i]) / (cycles[i + 1] - cycles[i]);
            warped.push_back ((1.0 - t) * x[from + i] + t * x[std::min (x.size() - 1, from + i + 1)]);
        }

        const int lo = (int) (0.8 * pointsPerCycle), hi = (int) (1.25 * pointsPerCycle);
        const size_t n = warped.size() - (size_t) hi - 2;
        std::vector<double> r ((size_t) hi + 2, 0.0);
        for (int lag = lo - 1; lag <= hi + 1; ++lag)
        {
            double sum = 0.0, e1 = 0.0, e2 = 0.0;
            for (size_t k = 0; k < n; ++k)
            {
                sum += warped[k] * warped[k + (size_t) lag];
                e1  += warped[k] * warped[k];
                e2  += warped[k + (size_t) lag] * warped[k + (size_t) lag];
            }
            r[(size_t) lag] = sum / std::sqrt (e1 * e2 + 1.0e-30);
        }
        int best = lo;
        for (int lag = lo; lag <= hi; ++lag)
            if (r[(size_t) lag] > r[(size_t) best])
                best = lag;
        const double a = r[(size_t) best - 1], b = r[(size_t) best], c = r[(size_t) best + 1];
        const double denom = a - 2.0 * b + c;
        const double period = (double) best + (denom != 0.0 ? 0.5 * (a - c) / denom : 0.0);
        return cents ((double) pointsPerCycle / period);
    }

    std::unique_ptr<SampleData> sineSample (double hz, double seconds)
    {
        juce::AudioBuffer<float> b (1, (int) (seconds * rate));
        for (int i = 0; i < b.getNumSamples(); ++i)
            b.setSample (0, i, 0.5f * (float) std::sin (juce::MathConstants<double>::twoPi * hz * i / rate));
        juce::String error;
        return SampleData::create (b, rate, { "sine", {}, false }, error);
    }

    using Source = NeonSynthVoice::Source;

    const char* nameOf (Source s)
    {
        switch (s)
        {
            case Source::oscillator: return "Oscillator";
            case Source::sample:     return "Sample";
            case Source::granular:   return "Granular";
            case Source::random:     return "Random";
        }
        return "?";
    }

    NeonSynthVoice::Params voiceParams (Source source, const SampleData* sample, const PitchEnvelopeSettings& pitchEnv)
    {
        NeonSynthVoice::Params p;
        p.waveform = PolyBlepOscillator::sine;
        p.filterOn = false;
        p.adsr = { 0.001f, 0.1f, 1.0f, 0.1f };
        p.source = source;
        p.sample = sample;
        p.sampleSettings.rootNote = 60;
        p.sampleSettings.loopMode = SampleReader::loop;
        p.sampleSettings.start = 0.0f;
        p.sampleSettings.loopStart = 0.0f;
        p.sampleSettings.loopEnd = 1.0f;
        // One grain of 500 ms from the note's start, the next not before 0.7 s: overlapping grains
        // start at their own phases, so their sum wanders in phase as they fade in and out, which
        // would be measured as pitch. One grain alone is a clean tone, bent as the voice bends it.
        p.grainSettings.sizeSeconds = 0.5f;
        p.grainSettings.density = 1.0f;
        p.grainSettings.spray = 0.0f;
        p.grainSettings.position = 0.0f;
        p.pitchEnv = pitchEnv;
        return p;
    }

    /** One held note on one voice (no modulation), `seconds` long; the left channel. */
    std::vector<float> renderVoice (Source source, const SampleData* sample, int note, double seconds,
                                    const PitchEnvelopeSettings& pitchEnv)
    {
        constexpr int blockSize = 256;
        NeonSynthVoice voice;
        voice.setVoiceIndex (0);
        voice.prepare (rate, blockSize);
        const auto p = voiceParams (source, sample, pitchEnv);
        voice.setParameters (p);
        NeonSynthSound sound;
        voice.startNote (note, 1.0f, &sound, 0);

        const int total = (int) (seconds * rate);
        std::vector<float> out;
        juce::AudioBuffer<float> buffer (2, blockSize);
        for (int done = 0; done < total; done += blockSize)
        {
            const int n = std::min (blockSize, total - done);
            voice.setParameters (p);
            ModulationBlock block;
            block.numSamples = n;
            voice.setModulation (block);
            buffer.clear();
            voice.renderNextBlock (buffer, 0, n);
            out.insert (out.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + n);
        }
        return out;
    }

    void voiceTests()
    {
        std::printf ("\nThrough the voice: the pitch at the start and after DECAY, on every source\n");
        char what[320];
        auto sine = sineSample (440.0, 8.0);   // root 60: note 60 plays 440 Hz (8 s: a grain at 4x for 0.5 s reads 2 s)

        for (const auto source : { Source::oscillator, Source::sample, Source::granular, Source::random })
            for (const float amount : { 12.0f, -12.0f, 48.0f, -48.0f })
            {
                // The note: 220 Hz for +-12; for +-48, 110 Hz up or 1760 Hz down (both ends audible).
                const double noteHz = std::abs (amount) == 12.0f ? 220.0 : amount > 0.0f ? 110.0 : 1760.0;
                const bool fromSample = source == Source::sample || source == Source::granular;
                const int note = (int) std::lround ((fromSample ? 60.0 : 69.0) + 12.0 * std::log2 (noteHz / 440.0));   // the sample: 440 Hz at 60
                const double startHz = noteHz * std::exp2 (amount / 12.0);
                // Past the 1 ms attack; the grain (see voiceParams()) is still fading in until about 20 ms.
                const double attack = source == Source::granular ? 0.02 : 0.003;

                // At the start: DECAY 5 s, a window of 30 ms (at least 6 cycles of the start pitch).
                const auto slow = settings (amount, PitchEnvelopeSettings::maxDecaySeconds);
                const double window = std::max (0.03, 6.0 / std::min (noteHz, startHz));
                const auto atStart = renderVoice (source, sine.get(), note, attack + window + 0.01, slow);
                const double startError = centsFromModel (atStart, (size_t) (attack * rate), window, noteHz,
                                                          [&] (juce::int64 n) { return modelRatio (slow, n); });

                // After DECAY (100 ms): the plain note, from DECAY on, measured against its own steady pitch.
                const auto fast = settings (amount, 0.1f);
                const auto after = renderVoice (source, sine.get(), note, 0.1 + window + 0.01, fast);
                const double afterError = centsFromModel (after, (size_t) (0.1 * rate), window, noteHz,
                                                          [] (juce::int64) { return 1.0; });

                std::snprintf (what, sizeof (what), "%-10s %+3.0f semitones on %.0f Hz: at the start %+.2f cents from note + AMOUNT (%.1f Hz), "
                               "after DECAY %+.2f cents from the note",
                               nameOf (source), amount, noteHz, startError, startHz, afterError);
                check (std::abs (startError) < centsTolerance && std::abs (afterError) < centsTolerance, what);
            }
    }

    //==========================================================================
    // Through the processor (and, for SLIDE, a PlayingSynthesiser of its own).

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

    Event noteOn  (double seconds, int note, int velocity = 100) { return { seconds, juce::MidiMessage::noteOn (1, note, (juce::uint8) velocity), {}, 0.0f }; }
    Event noteOff (double seconds, int note)                     { return { seconds, juce::MidiMessage::noteOff (1, note), {}, 0.0f }; }
    Event change  (double seconds, const juce::String& id, float value) { return { seconds, juce::MidiMessage(), id, value }; }

    using Configure = std::function<void (NeonSynthProcessor&)>;

    /** The left channel of `seconds` through a fresh processor: sine, filter off, width 0,
        sustain 1, release 50 ms, then `configure`, then the events. */
    std::vector<float> render (const Configure& configure, const std::vector<Event>& events, double seconds,
                               double sampleRate = rate, int blockSize = 64)
    {
        auto p = std::make_unique<NeonSynthProcessor>();
        setParameter (*p, "waveform", 0.0f);
        setParameter (*p, "filterEnabled", 0.0f);
        setParameter (*p, "width", 0.0f);
        setParameter (*p, "sustain", 1.0f);
        setParameter (*p, "release", 0.05f);
        configure (*p);
        p->setRateAndBufferSizeDetails (sampleRate, blockSize);
        p->prepareToPlay (sampleRate, blockSize);

        std::vector<float> audio;
        juce::AudioBuffer<float> buffer (2, blockSize);
        juce::MidiBuffer midi;
        const auto total = (juce::int64) (seconds * sampleRate);
        for (juce::int64 start = 0; start < total; start += blockSize)
        {
            midi.clear();
            for (const auto& e : events)
            {
                const auto at = (juce::int64) std::llround (e.seconds * sampleRate);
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

    float largestStep (const std::vector<float>& x, double fromSeconds, double toSeconds)
    {
        float most = 0.0f;
        for (auto i = (size_t) (fromSeconds * rate) + 1; i < std::min (x.size(), (size_t) (toSeconds * rate)); ++i)
            most = std::max (most, std::abs (x[i] - x[i - 1]));
        return most;
    }

    /** A second note `at` seconds into a first one: its pitch over 40 ms from `from`, against the
        drop carried on from the first note and against a drop restarted by the second. */
    struct Carried { double carried, restarted; };

    Carried measureSecondNote (const std::vector<float>& out, int secondNote, double at, double from, const PitchEnvelopeSettings& s)
    {
        const double window = 0.04;
        const auto first = (juce::int64) (at * rate);
        const double carried   = centsFromModel (out, (size_t) (from * rate), window, midiHz (secondNote),
                                                 [&] (juce::int64 n) { return modelRatio (s, n); });
        const double restarted = centsFromModel (out, (size_t) (from * rate), window, midiHz (secondNote),
                                                 [&] (juce::int64 n) { return modelRatio (s, n - first); });
        return { carried, restarted };
    }

    /** Within 5 cents of the drop it should follow, and over a semitone from the other. */
    bool carriedOrRestarted (const Carried& m, bool carried)
    {
        const double right = carried ? m.carried : m.restarted, wrong = carried ? m.restarted : m.carried;
        return std::abs (right) < centsTolerance && std::abs (wrong) > 100.0;
    }

    void legatoTests()
    {
        std::printf ("\nA legato step carries the drop on; a new note restarts it\n");
        char what[320];
        const auto s = settings (12.0f, 1.0f);   // at 0.2 s still 2.4 semitones up: a restart is 12
        const double at = 0.2;

        for (const bool legato : { true, false })
        {
            const auto out = render ([&] (NeonSynthProcessor& p)
                                     {
                                         setParameter (p, "voiceCount", 1.0f);
                                         setParameter (p, "legato", legato ? 1.0f : 0.0f);
                                         setParameter (p, "attack", 0.001f);
                                         setParameter (p, "pitchEnvAmount", s.amountSemitones);
                                         setParameter (p, "pitchEnvDecay", s.decaySeconds * 1000.0f);
                                     },
                                     { noteOn (0.0, 57), noteOn (at, 64), noteOff (0.5, 64), noteOff (0.5, 57) }, 0.6);
            const auto m = measureSecondNote (out, 64, at, at + 0.005, s);   // (past a steal's 5 ms fade)
            std::snprintf (what, sizeof (what), "%s: the second note sounds %+.2f cents from the drop carried on, %+.1f from one restarted",
                           legato ? "LEGATO (Voices 1), keys overlapping" : "Voices 1 without LEGATO (a steal)", m.carried, m.restarted);
            check (carriedOrRestarted (m, legato), what);
        }

        // The sequencer's SLIDE: channel-16 MIDI on a PlayingSynthesiser, exactly as the sequencer
        // sends a step marked SLIDE into the next (CC 68 down, the new note-on, the old note-off,
        // CC 68 up, all at one sample); unmarked, the same overlap retriggers.
        for (const bool marked : { true, false })
        {
            PlayingSynthesiser synth;
            std::vector<NeonSynthVoice*> voices;
            for (int i = 0; i < 4; ++i)
            {
                auto* v = new NeonSynthVoice();
                v->setVoiceIndex (i);
                synth.addVoice (v);
                voices.push_back (v);
            }
            synth.addSound (new NeonSynthSound());
            synth.setCurrentPlaybackSampleRate (rate);
            for (auto* v : voices)
                v->prepare (rate, 512);
            auto params = voiceParams (Source::oscillator, nullptr, s);
            const auto t = (juce::int64) (at * rate);
            std::vector<std::pair<juce::int64, juce::MidiMessage>> messages { { 0, juce::MidiMessage::noteOn (16, 57, (juce::uint8) 100) } };
            if (marked)
                messages.push_back ({ t, juce::MidiMessage::controllerEvent (16, 68, 127) });
            messages.push_back ({ t, juce::MidiMessage::noteOn (16, 64, (juce::uint8) 100) });
            messages.push_back ({ t, juce::MidiMessage::noteOff (16, 57) });
            if (marked)
                messages.push_back ({ t, juce::MidiMessage::controllerEvent (16, 68, 0) });

            std::vector<float> out;
            juce::AudioBuffer<float> buffer (2, 512);
            juce::MidiBuffer midi;
            for (juce::int64 start = 0; start < (juce::int64) (0.4 * rate); start += 512)
            {
                midi.clear();
                for (const auto& [sample, message] : messages)
                    if (sample >= start && sample < start + 512)
                        midi.addEvent (message, (int) (sample - start));
                for (auto* v : voices)
                {
                    v->setParameters (params);
                    v->setModulation ({});
                }
                buffer.clear();
                synth.renderNextBlock (buffer, midi, 0, 512);
                out.insert (out.end(), buffer.getReadPointer (0), buffer.getReadPointer (0) + 512);
            }
            // Unmarked, the new note starts on another voice while the old one releases (100 ms):
            // measured past the release, where only the new note sounds.
            const auto m = measureSecondNote (out, 64, at, marked ? at + 0.005 : at + 0.15, s);
            std::snprintf (what, sizeof (what), "SLIDE step %s: the next step sounds %+.2f cents from the drop carried on, %+.1f from one restarted",
                           marked ? "marked" : "unmarked (a new voice)", m.carried, m.restarted);
            check (carriedOrRestarted (m, marked), what);
        }
    }

    void processorTests()
    {
        std::printf ("\nThrough the processor\n");
        char what[320];
        const char* sources[] = { "Oscillator", "Sample", "Granular", "Random" };

        // AMOUNT 0 with DECAY moved: bit-identical to the untouched defaults.
        const std::vector<Event> notes { noteOn (0.0, 57), noteOn (0.05, 64), noteOff (0.3, 57), noteOn (0.35, 69), noteOff (0.5, 64), noteOff (0.55, 69) };
        for (int source = 0; source < 4; ++source)
        {
            const auto base = [source] (NeonSynthProcessor& p)
            {
                setParameter (p, "voiceCount", 16.0f);
                setParameter (p, "source", (float) source);
                setParameter (p, "waveform", 3.0f);
                setParameter (p, "lfoPitch", 1.0f);   // the pitch moves: the pitched path too
            };
            const auto untouched = render (base, notes, 0.7);
            const auto moved = render ([base] (NeonSynthProcessor& p)
                                       {
                                           base (p);
                                           setParameter (p, "pitchEnvDecay", 4321.0f);
                                           setParameter (p, "pitchEnvAmount", 0.0f);
                                       }, notes, 0.7);
            std::snprintf (what, sizeof (what), "%s: AMOUNT 0 with DECAY moved renders bit for bit as the defaults", sources[source]);
            check (identical (untouched, moved), what);

            const auto on = render ([base] (NeonSynthProcessor& p)
                                    {
                                        base (p);
                                        setParameter (p, "pitchEnvAmount", -7.0f);
                                    }, notes, 0.7);
            std::snprintf (what, sizeof (what), "%s: AMOUNT -7 changes the sound and stays finite", sources[source]);
            check (! identical (untouched, on) && std::all_of (on.begin(), on.end(), [] (float v) { return std::isfinite (v); }), what);
        }

        // AMOUNT and DECAY are read by each note: turning them while one sounds changes nothing.
        {
            const auto configure = [] (NeonSynthProcessor& p)
            {
                setParameter (p, "pitchEnvAmount", 5.0f);
                setParameter (p, "pitchEnvDecay", 300.0f);
            };
            const auto still = render (configure, { noteOn (0.0, 60), noteOff (0.5, 60) }, 0.6);
            const auto turned = render (configure, { noteOn (0.0, 60), change (0.05, "pitchEnvAmount", 30.0f), change (0.1, "pitchEnvDecay", 5.0f),
                                                     change (0.2, "pitchEnvAmount", 0.0f), noteOff (0.5, 60) }, 0.6);
            check (identical (still, turned), "AMOUNT and DECAY turned while a note sounds: nothing changes until the next note (bit for bit)");
        }

        // No click on retrigger: one sine voice retriggered, mid-drop too.
        for (const float amount : { 24.0f, -24.0f })
        {
            const auto configure = [] (float a)
            {
                return [a] (NeonSynthProcessor& p)
                {
                    setParameter (p, "voiceCount", 1.0f);
                    setParameter (p, "pitchEnvAmount", a);
                    setParameter (p, "pitchEnvDecay", 100.0f);
                };
            };
            const int highest = 69 + (int) std::max (0.0f, amount);
            const float steady = largestStep (render (configure (0.0f), { noteOn (0.0, highest, 127) }, 0.5), 0.1, 0.5);
            const auto retriggered = render (configure (amount), { noteOn (0.0, 69, 127), noteOn (0.3, 69, 127), noteOn (0.33, 69, 127),
                                                                   noteOn (0.36, 64, 127), noteOn (0.5, 69, 127) }, 0.7);
            const float step = largestStep (retriggered, 0.05, 0.7);
            std::snprintf (what, sizeof (what), "AMOUNT %+.0f, retriggered at 0.3, 0.33 (mid-drop), 0.36 and 0.5 s: largest step %.4f (limit 1.1 x %.4f, a steady tone at MIDI %d)",
                           amount, step, steady, highest);
            check (step <= 1.1f * steady, what);
        }

        // Finite at every rate, on every source, at the extremes.
        {
            bool allFinite = true, underCeiling = true;
            float loudest = 0.0f;
            int renders = 0;
            for (const double sampleRate : { 44100.0, 48000.0, 96000.0, 192000.0 })
                for (int source = 0; source < 4; ++source)
                    for (const float amount : { 48.0f, -48.0f })
                        for (const float decayMs : { 1.0f, 5000.0f })
                        {
                            const auto out = render ([&] (NeonSynthProcessor& p)
                                                     {
                                                         setParameter (p, "source", (float) source);
                                                         setParameter (p, "waveform", 3.0f);
                                                         setParameter (p, "pitchEnvAmount", amount);
                                                         setParameter (p, "pitchEnvDecay", decayMs);
                                                     },
                                                     { noteOn (0.0, 36, 127), noteOn (0.0, 96, 127), noteOn (0.2, 60, 127), noteOn (0.4, 36, 127),
                                                       noteOff (0.6, 36), noteOff (0.6, 60), noteOff (0.6, 96) }, 0.8, sampleRate, 512);
                            ++renders;
                            for (const float v : out)
                            {
                                allFinite = allFinite && std::isfinite (v);
                                loudest = std::max (loudest, std::abs (v));
                            }
                        }
            underCeiling = loudest < 1.0f;
            std::snprintf (what, sizeof (what), "%d renders at 44.1-192 kHz, every source, AMOUNT +-48, DECAY 1 ms and 5 s: all finite (%s), loudest %.3f (under 1)",
                           renders, allFinite ? "yes" : "NO", loudest);
            check (allFinite && underCeiling, what);
        }
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;   // the processor's message-thread parts

    envelopeTests();
    voiceTests();
    legatoTests();
    processorTests();

    std::printf ("\n%s (%d failure%s)\n", failures == 0 ? "ALL PASSED" : "SOME TESTS FAILED", failures, failures == 1 ? "" : "s");
    return failures == 0 ? 0 : 1;
}
