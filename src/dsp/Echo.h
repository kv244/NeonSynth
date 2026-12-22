// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

/**
    @file Echo.h

    v1.15.0 "Space": the echo (a stereo delay), after the chorus on the summed voices.

    The time. With SYNC on, one of nine divisions of the tempo: divisionBeats[division] x 60 /
    bpm seconds, bpm being the host's tempo or, without one, the Sequencer Tempo parameter (as
    the LFO's). With SYNC off, TIME in ms (1..2000). The tempo is held to minBpm and above, so
    no echo is longer than maxDelaySeconds (a 1/2 note at 40 BPM, 3 s).

    The loop, on each side:

        in --(+)--> [ delay line ] --> Hermite tap --> TONE low-pass --> soft clip --> wet
              ^                                                                      |
              +---------------------------- x FEEDBACK <----------------------------+

        out = in + MIX x wet

    So the dry signal passes at its own level whatever MIX is (a session that turns the echo
    on and back off renders the dry sound exactly), and MIX 100% plays the repeats at the
    level they have in the loop. Each pass goes through the TONE low-pass once more, so each
    repeat is darker than the last, as on a tape or bucket-brigade echo. The soft clipper
    (linear to clipKnee, then bending towards clipCeiling, never above it) bounds the repeats
    whatever the input and the settings. Its slope is never above 1, and nor is the gain of
    the low-pass or of the Hermite tap at any frequency, so with FEEDBACK at most 95% every
    pass is at least 0.45 dB quieter than the one before: any setting dies away.

    PING-PONG: the two sides are summed to mono (their mean) into the left line, the left
    line's repeats feed the right line and the right line's feed the left. The first repeat is
    on the left, the second on the right, and so on: L, R, L... Turning PING-PONG on or off
    crossfades the routing over smoothingSeconds, so the switch does not click.

    The delay line, one per side, is allocated in prepare() for maxDelaySeconds plus the Hermite
    tap's margin at the session's rate (4.6 MB for the pair at 192 kHz). It is read with one
    4-point, third-order Hermite (Catmull-Rom) tap, as Feedback.h's comb: flat in level at
    every fractional position and continuous in its slope as the read point moves. The tap
    reads delaySamples - the low-pass's group delay at low frequencies, a / (1 - a) samples
    for the one-pole y += (1 - a)(x - y): so the repeats land at whole multiples of the time
    asked even at 192 kHz, where TONE 20 kHz alone would add a sample a pass.

    TIME glides. When the tempo or the knob moves, the delay follows its new length through a
    one-pole glide with a time constant of glideSeconds (50 ms), and never faster than
    maxGlideRate samples per sample: the read point then moves between standing still and
    twice the normal speed, a short pitch bend of at most an octave up (the delay getting
    shorter) and never backwards, as a tape echo whose heads move. A small change settles in
    about 150 ms; a large one is limited by the rate (from 2 s to 100 ms takes 1.9 s).
    FEEDBACK, TONE and MIX glide over smoothingSeconds (20 ms), so turning them never
    zippers.

    The tail. With no input, each repeat is at most FEEDBACK times the one before and none is
    above clipCeiling, so the wet signal is under silenceLevel (-120 dBFS) after
    ln (silenceLevel / clipCeiling) / ln (FEEDBACK) further repeats: tailSeconds() gives that
    time for the settings (with SYNC on, at minBpm, the slowest tempo, so it holds at any).
    At FEEDBACK 95% that is 270 repeats (273 with the first and tailMarginRepeats), 102 s at
    375 ms and 819 s at 3 s: maxTailSeconds is the longest. The host is told the tail for what
    the loop holds now (NeonSynthProcessor::getTailLengthSeconds()): the envelope of the loop's
    content (its largest level over at least the last delay, then falling by FEEDBACK per delay) gives the tail
    that ends on silence, so a quiet or finished echo reports none. Before any audio has been
    processed (after reset()) the bound above is reported.

    MIX 0 skips the stage: the processor does not call process() while isActive() is false.
    Turning MIX to 0 fades the wet signal out over smoothingSeconds; isActive() stays true
    until the fade has ended. The lines then hold what was in them; the next process() after
    MIX rises again takes them as silence until they have been written over (the old repeats do
    not come back; see start()) and starts every glide at its target. reset() clears the lines.

    Nothing here allocates or locks on the audio thread.
*/
struct EchoSettings
{
    bool  sync      = true;     // ECHO SYNC: TIME from the division and the tempo
    int   division  = 4;        // ECHO DIVISION, an index into Echo::divisionBeats (4 = 1/8 dotted)
    float timeMs    = 350.0f;   // ECHO TIME, 1..2000 ms, with SYNC off
    float feedback  = 0.35f;    // ECHO FEEDBACK, 0..0.95
    float toneHz    = 6000.0f;  // ECHO TONE, the loop's low-pass, 500 Hz..20 kHz
    bool  pingPong  = true;     // PING-PONG
    float mix       = 0.0f;     // ECHO MIX, 0..1: 0 skips the stage
};

class Echo
{
public:
    /** The divisions' lengths in beats, in the order of the echoDivision parameter's choices:
        1/2, 1/4 dotted, 1/4, 1/4T, 1/8 dotted, 1/8, 1/8T, 1/16 dotted, 1/16. */
    static constexpr std::array<double, 9> divisionBeats { 2.0, 1.5, 1.0, 2.0 / 3.0, 0.75, 0.5, 1.0 / 3.0, 0.375, 0.25 };
    static constexpr double minBpm = 40.0;                                    // the sequencer's slowest tempo
    static constexpr double maxDelaySeconds = 2.0 * 60.0 / minBpm;           // a 1/2 note at 40 BPM: 3 s
    static constexpr float  minTimeMs = 1.0f, maxTimeMs = 2000.0f;
    static constexpr float  maxFeedback = 0.95f;
    static constexpr float  minToneHz = 500.0f, maxToneHz = 20000.0f;

    /** The loop's soft clipper: linear up to the knee (-6 dBFS), then bending towards the ceiling (0 dBFS). */
    static constexpr float clipKnee = 0.5f;
    static constexpr float clipCeiling = 1.0f;

    /** The tail ends when the repeats are under this level: -120 dBFS. */
    static constexpr double silenceLevel = 1.0e-6;

    /** Repeats counted on top of the computed ones in tailSeconds(), a margin for the glide and rounding. */
    static constexpr int tailMarginRepeats = 2;

    /**
        The longest tail, what tailSeconds() gives at the longest echo (3 s) and FEEDBACK 95%:
        (ceil (ln 1e-6 / ln 0.95) + 1 + tailMarginRepeats) x 3 s = (270 + 1 + 2) x 3 = 819 s.
        EchoTests checks that it is tailSeconds() of those settings, and no less than any other.
    */
    static constexpr double maxTailSeconds = 819.0;

    /** TIME's glide: the one-pole's time constant, and the fastest the delay may change (samples per sample). */
    static constexpr double glideSeconds = 0.05;
    static constexpr double maxGlideRate = 1.0;

    /** FEEDBACK, TONE, MIX and the PING-PONG routing glide this long. */
    static constexpr double smoothingSeconds = 0.02;

    /** The shortest delay the tap reads, in samples: it reads one sample either side, all of them already written. */
    static constexpr double minDelaySamples = 3.0;

    /** The line's samples beyond the longest delay, for the Hermite tap's reach. */
    static constexpr int guardSamples = 4;

    /** The tempo the host may give is held to this range. */
    static constexpr double maxBpm = 999.0;

    /**
        The tail for what the loop holds: `level` is the envelope of the repeats (getEnvelopeLevel()).
        A negative level (nothing processed yet) gives the bound of tailSeconds (s).
    */
    static double tailSeconds (const EchoSettings& s, float level) noexcept
    {
        if (level < 0.0f)
            return tailSeconds (s);
        if (level <= silenceLevel)
            return 0.0;
        const double seconds = delaySeconds (s, minBpm);
        const double feedback = juce::jlimit (0.0, (double) maxFeedback, (double) s.feedback);
        const double from = juce::jmin ((double) clipCeiling, (double) level);
        double repeats = 1.0 + tailMarginRepeats;
        if (feedback > silenceLevel)
            repeats += std::ceil (std::log (silenceLevel / from) / std::log (feedback));
        return repeats * seconds;
    }

    /** The loudest content of the loop (the input and its repeats), falling by FEEDBACK per delay, after the last process(); -1 after reset(). */
    float getEnvelopeLevel() const noexcept   { return envelopeLevel.load (std::memory_order_relaxed); }

    /** The echo's time in seconds for these settings at this tempo (bpm held to minBpm..maxBpm). */
    static double delaySeconds (const EchoSettings& s, double bpm) noexcept
    {
        // @code echoSync=s.sync:bool echoDivision=s.division:index echoTime=s.timeMs
        if (s.sync)
        {
            const auto index = (size_t) juce::jlimit (0, (int) divisionBeats.size() - 1, s.division);
            return divisionBeats[index] * 60.0 / juce::jlimit (minBpm, maxBpm, bpm);
        }
        return (double) juce::jlimit (minTimeMs, maxTimeMs, s.timeMs) * 0.001;
        // @end
    }

    /**
        How long the repeats take to fall under silenceLevel after the input stops, for these
        settings (MIX aside), with SYNC on at the slowest tempo: one repeat for the first,
        then as many as FEEDBACK needs from clipCeiling, plus tailMarginRepeats.
    */
    static double tailSeconds (const EchoSettings& s) noexcept
    {
        const double seconds = delaySeconds (s, minBpm);
        const double feedback = juce::jlimit (0.0, (double) maxFeedback, (double) s.feedback);
        double repeats = 1.0 + tailMarginRepeats;
        if (feedback > silenceLevel)
            repeats += std::ceil (std::log (silenceLevel / clipCeiling) / std::log (feedback));
        return repeats * seconds;
    }

    /** Allocates the lines for maxDelaySeconds at this rate. Not on the audio thread. */
    void prepare (double newSampleRate)
    {
        sampleRate = newSampleRate;
        maxDelay = maxDelaySeconds * sampleRate;
        const auto length = (size_t) std::ceil (maxDelay) + (size_t) guardSamples;
        for (auto& line : lines)
            line.assign (length, 0.0f);
        const double smoothing = smoothingSeconds;
        mixGain.reset (sampleRate, smoothing);
        feedbackGain.reset (sampleRate, smoothing);
        toneHz.reset (sampleRate, smoothing);
        pingPongAmount.reset (sampleRate, smoothing);
        glideCoefficient = 1.0 - std::exp (-1.0 / (glideSeconds * sampleRate));
        setSettings (settings, tempo);
        reset();
    }

    /** Clears the lines and the filters; the next process() starts every glide at its target. */
    void reset() noexcept
    {
        for (auto& line : lines)
            std::fill (line.begin(), line.end(), 0.0f);
        for (auto& side : sides)
            side = {};
        writeIndex = 0;
        written = (int) lines[0].size();   // all of it is silence
        clearEnvelope();
        envelopeLevel.store (-1.0f, std::memory_order_relaxed);
        fresh = true;
    }

    /** bpm: the host's tempo, or the Sequencer Tempo parameter without one (as the LFO). */
    void setSettings (const EchoSettings& s, double bpm) noexcept
    {
        settings = s;
        tempo = bpm;
        targetDelay = juce::jlimit (minDelaySamples, maxDelay, delaySeconds (s, bpm) * sampleRate);
        mixGain.setTargetValue (juce::jlimit (0.0f, 1.0f, s.mix));
        feedbackGain.setTargetValue (juce::jlimit (0.0f, maxFeedback, s.feedback));
        toneHz.setTargetValue (juce::jlimit (minToneHz, maxToneHz, s.toneHz));
        pingPongAmount.setTargetValue (s.pingPong ? 1.0f : 0.0f);
    }

    /** False at MIX 0 (once any fade to 0 has ended): the stage is skipped. */
    bool isActive() const noexcept   { return settings.mix > 0.0f || mixGain.getCurrentValue() > 0.0f; }

    /** In place, on the stereo pair. Audio thread; allocates nothing. */
    void process (float* left, float* right, int numSamples) noexcept
    {
        if (lines[0].empty())
            return;   // not prepared
        if (fresh)
            start();

        const int length = (int) lines[0].size();
        float* const lineL = lines[0].data();
        float* const lineR = lines[1].data();
        auto& sideL = sides[0];
        auto& sideR = sides[1];

        // The envelope falls by one repeat's FEEDBACK per delay (per sample: feedback^(1/delay)).
        const float envelopeDecay = feedbackGain.getTargetValue() > 0.0f
            ? (float) std::pow ((double) feedbackGain.getTargetValue(), 1.0 / juce::jmax (1.0, currentDelay)) : 0.0f;

        const int envelopeWindow = juce::jmax (1, (int) std::ceil (juce::jmax (currentDelay, targetDelay)));

        for (int n = 0; n < numSamples; ++n)
        {
            if (toneHz.isSmoothing())
                updateTone (toneHz.getNextValue());
            const float mix = mixGain.getNextValue();
            const float feedback = feedbackGain.getNextValue();
            const float pingPong = pingPongAmount.getNextValue();

            const double step = juce::jlimit (-maxGlideRate, maxGlideRate, (targetDelay - currentDelay) * glideCoefficient);
            currentDelay += step;
            const double tapDelay = juce::jmax (minDelaySamples, currentDelay - toneDelay);
            const int whole = (int) tapDelay;
            const float t = 1.0f - (float) (tapDelay - (double) whole);
            int base = writeIndex - whole - 1;
            if (base < 0)
                base += length;

            const bool heard = whole <= written + guardSamples;   // else from before start(): silence
            const float wetL = shape (sideL, heard ? readHermite (lineL, length, base, t) : 0.0f);
            const float wetR = shape (sideR, heard ? readHermite (lineR, length, base, t) : 0.0f);

            const float inL = left[n], inR = right[n];
            // @code echoFeedback=feedback echoPingPong=pingPong
            const float mono = 0.5f * (inL + inR);
            const float straight = 1.0f - pingPong;
            lineL[writeIndex] = straight * (inL + feedback * wetL) + pingPong * (mono + feedback * wetR);
            lineR[writeIndex] = straight * (inR + feedback * wetR) + pingPong * (feedback * wetL);
            // @end

            // What was written in this window and the one before (each a delay long) is still to be
            // heard, whatever FEEDBACK is; older content has been round at least once.
            windowPeak = juce::jmax (windowPeak, std::abs (lineL[writeIndex]), std::abs (lineR[writeIndex]));
            envelope = juce::jmax (windowPeak, previousWindowPeak, envelope * envelopeDecay);
            if (++windowSamples >= envelopeWindow)
            {
                previousWindowPeak = windowPeak;
                windowPeak = 0.0f;
                windowSamples = 0;
            }

            if (written < length)
                ++written;
            if (++writeIndex == length)
                writeIndex = 0;

            // @code echoMix=mix
            left[n]  = inL + mix * wetL;
            right[n] = inR + mix * wetR;
            // @end
        }
        envelopeLevel.store (envelope, std::memory_order_relaxed);

        if (settings.mix <= 0.0f && mixGain.getCurrentValue() <= 0.0f)
            fresh = true;   // faded out: the stage is skipped from here, and the lines count as silent when it comes back
    }

private:
    struct Side
    {
        float lowpass = 0.0f;
    };

    /** The first process() after reset() or after a fade to 0: an empty line, and every glide at its target.
        Clearing up to 3 s of samples here cost more than a small block's time (v1.18.3), so only the few
        samples a tap can straddle are cleared, and process() takes anything older as silence. */
    void start() noexcept
    {
        const int length = (int) lines[0].size();
        for (auto& line : lines)
            for (int i = 1; i <= 2 * guardSamples; ++i)
                line[(size_t) ((writeIndex - i + length) % length)] = 0.0f;
        for (auto& side : sides)
            side = {};
        written = 0;
        clearEnvelope();
        currentDelay = targetDelay;
        mixGain.setCurrentAndTargetValue (mixGain.getTargetValue());
        feedbackGain.setCurrentAndTargetValue (feedbackGain.getTargetValue());
        toneHz.setCurrentAndTargetValue (toneHz.getTargetValue());
        pingPongAmount.setCurrentAndTargetValue (pingPongAmount.getTargetValue());
        updateTone (toneHz.getCurrentValue());
        fresh = false;
    }

    void clearEnvelope() noexcept
    {
        envelope = windowPeak = previousWindowPeak = 0.0f;
        windowSamples = 0;
    }

    /** The one-pole's coefficient for this cutoff, and its group delay at low frequencies in samples. */
    void updateTone (float hz) noexcept
    {
        // @code echoTone=hz
        const double a = std::exp (-juce::MathConstants<double>::twoPi * (double) hz / sampleRate);
        toneCoefficient = (float) (1.0 - a);
        toneDelay = a / (1.0 - a);
        // @end
    }

    /** TONE, then the soft clip. */
    float shape (Side& side, float x) const noexcept
    {
        side.lowpass += toneCoefficient * (x - side.lowpass);
        return softClip (side.lowpass);
    }

    /**
        Linear to clipKnee, then u (27 + u^2) / (27 + 9 u^2) of the way on to clipCeiling (the
        output clipper's curve, NeonSynthProcessor::softClip): slope 1 at the knee, never above
        1, the ceiling reached with zero slope at u = 3 and held above.
    */
    static float softClip (float x) noexcept
    {
        const float magnitude = std::abs (x);
        if (magnitude <= clipKnee)
            return x;
        constexpr float range = clipCeiling - clipKnee;
        const float u = juce::jmin ((magnitude - clipKnee) / range, 3.0f);
        const float bend = u * (27.0f + u * u) / (27.0f + 9.0f * u * u);
        return x < 0.0f ? -(clipKnee + range * bend) : clipKnee + range * bend;
    }

    /** Catmull-Rom between line[base] and line[base + 1], t of the way (base - 1 .. base + 2 read, wrapping). */
    static float readHermite (const float* line, int length, int base, float t) noexcept
    {
        const int i0 = base;
        const int im1 = i0 == 0 ? length - 1 : i0 - 1;
        const int i1 = i0 + 1 == length ? 0 : i0 + 1;
        const int i2 = i1 + 1 == length ? 0 : i1 + 1;
        const float xm1 = line[im1], x0 = line[i0], x1 = line[i1], x2 = line[i2];
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * t + c2) * t + c1) * t + x0;
    }

    double sampleRate = 44100.0;
    double tempo = 120.0;
    EchoSettings settings;

    std::array<std::vector<float>, 2> lines;   // sized in prepare()
    std::array<Side, 2> sides;
    int writeIndex = 0, written = 0;
    bool fresh = true;
    float envelope = 0.0f;                        // the loudest content of the loop, falling by FEEDBACK per delay (audio thread)
    float windowPeak = 0.0f, previousWindowPeak = 0.0f;   // the loudest sample written in this delay-long window, and in the last
    int windowSamples = 0;
    std::atomic<float> envelopeLevel { -1.0f };   // the envelope after the last process(), for the host's tail (message thread reads)

    double maxDelay = maxDelaySeconds * 44100.0;
    double targetDelay = minDelaySamples, currentDelay = minDelaySamples;
    double glideCoefficient = 1.0;
    float toneCoefficient = 1.0f;
    double toneDelay = 0.0;

    juce::SmoothedValue<float> mixGain { 0.0f }, feedbackGain { 0.0f }, pingPongAmount { 1.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> toneHz { 6000.0f };
};
