// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <cmath>
#include <vector>

/**
    @file Feedback.h

    v1.14.0 "Feedback": the voice's output fed back into the voice, by three routes.

    One tap per voice: the filter's output one sample late (the previous sample), before pan.
    The voice (NeonSynthVoice.h) hands it over with push() at the end of every sample and asks
    the routes for their values at the start of the next:

      -> PITCH  pitchOffset(): a phase offset for the oscillators' phase-modulation input (the
                one FM uses, Oscillator.h), up to pitchPeakCycles (pi radians) at 100%.
      -> FOLD   foldScale(): the fold's DRIVE is multiplied by it, 1 + amount x the tap.
      -> DELAY  delayReturn(): the tap through a delay line one period of the voice's current
                pitch x TUNE long, added to the voice after the amp envelope, before the
                filter's drive. Positive amounts ring at every harmonic of 1 / delay, negative
                ones an octave lower on the odd harmonics. Capped at 98%, so it always decays.

    Each route shapes the tap with the same fixed soft clip, tanh (x / tapScale), so the routes
    see -1..1 whatever the level (a voice at full velocity, 0.25, reads as tanh 1), takes out
    its DC with a one-pole high-pass at 10 Hz (as CHARACTER's), and multiplies by its amount.
    The delay route's output is then scaled back to the voice's level (x tapScale), so the
    ringing never sums above about twice a note's own level.

    Each amount and TUNE glide over 10 ms; the delay's length follows the pitch through a
    5 ms one-pole glide, so a moving pitch bends the comb instead of clicking. The delay is
    read with one 4-point, third-order Hermite (Catmull-Rom) tap: flat enough in level at every
    fractional position (linear interpolation's treble loss changes with the position, so a
    moving delay would flutter the ringing's brightness), continuous in its slope as the read
    point moves (an allpass interpolator rings when the delay is modulated), and four reads.

    -> PITCH reads the mean of the last two shaped taps (as the DX7's operator feedback: without
    it the one-sample loop breaks into a period-2 oscillation above about 40%), low-passed at
    3 kHz, and never lets the read point run backwards (see pitchLowpassHz). The voice puts its
    output, after the tap, through one more 10 Hz DC blocker while -> PITCH or -> FOLD runs
    (blockOutputDc()). The voice also corrects the comb's length for the phase its loop's
    filters add, so the peaks land on the note (NeonSynthVoice::updateFeedbackDelay()).

    After the amp envelope has ended the comb rings on; it then fades 60 dB a second on top of its
    own decay (each trip round the loop loses 60 dB x the delay's length in seconds), and the voice
    ends once it has been under -90 dBFS for 10 ms (tailHasEnded()). A new note on a voice whose
    loop sounds fades the loop out over 2 ms and clears it.

    The buffer is allocated in prepare() for a 20 Hz period x 4 (200 ms) at the session's
    rate; longer periods clamp to it. Nothing here allocates on the audio thread.

    With all three amounts at 0 and at rest, isActive() is false and the voice does not run
    any of this: it renders v1.13's code, operation for operation.
*/
struct FeedbackSettings
{
    static constexpr float maxAmount = 1.0f;          ///< PITCH and FOLD: -100..100%
    static constexpr float maxDelayAmount = 0.98f;    ///< DELAY: -98..98%, so the comb always decays
    static constexpr float minTune = 0.25f, maxTune = 4.0f, defaultTune = 1.0f;   ///< the delay, in periods

    float pitch = 0.0f;   ///< -1..1
    float fold  = 0.0f;   ///< -1..1
    float delay = 0.0f;   ///< -0.98..0.98
    float tune  = defaultTune;
};

class FeedbackStage
{
public:
    /** The amounts and TUNE glide this long (10 ms), so turning them never zippers. */
    static constexpr double smoothingSeconds = 0.01;

    /** The delay's length follows the pitch through a one-pole glide of this time constant. */
    static constexpr double delayGlideSeconds = 0.005;

    /** A note starting on a voice whose loop is sounding fades the loop out over this long, then clears it. */
    static constexpr double clearFadeSeconds = 0.002;

    /** Each route's DC blocker: a one-pole high-pass at about 10 Hz. */
    static constexpr float dcBlockerHz = 10.0f;

    /** The soft clip's knee: the voice's level at full velocity (NeonSynthVoice::voiceGain). */
    static constexpr float tapScale = 0.25f;

    /**
        -> PITCH's modulator is the wave itself, which (unlike FM's sine) jumps at a sawtooth's
        or square's edge: read straight, the offset jumps by up to a third of a cycle in a sample,
        the read point runs back across the edge it has just passed, and the edges come out
        unsmoothed (measured: -12 dB of aliasing on a C3 sawtooth at 50%, where FM at the same
        deviation has -43 dB). Two things keep it band-limited, measured on the sine and the
        sawtooth from C3 to C7 (FeedbackTests prints the figures):
          - a one-pole low-pass at 3 kHz on the modulator, after the two-tap mean. Above about
            3 kHz this turns -> PITCH down with the note's height (-1.7 dB and a 35 degree lag at
            C7's 2.1 kHz), as the plan allows, and smooths the tap's own edges;
          - the offset may rise as fast as it likes but never falls faster than 0.9 x the
            oscillator's own step per sample, so the read point never moves backwards because
            of the feedback (FM's offset may still move it backwards, as in v1.13).
        With both, the sawtooth's aliasing stays within 4 dB of the dry sawtooth's at every
        amount, and the sine's under -70 dB up to 75% (-40 dB at 100% at C7, where FM at the same
        deviation has -15 dB).
    */
    static constexpr double pitchLowpassHz = 3000.0;
    static constexpr float maxBackwardSlew = 0.9f;

    /** -> PITCH at 100%: the peak phase offset, in cycles (0.5 = pi radians, an FM index of about 3). */
    static constexpr float pitchPeakCycles = 0.5f;

    /** The longest delay the buffer holds: the period of a 20 Hz note x TUNE 4 (200 ms). */
    static constexpr double lowestPeriodHz = 20.0;

    /** The shortest delay, in samples: the Hermite tap reads one sample either side, all of them already written. */
    static constexpr float minDelaySamples = 3.0f;

    /** The voice's ringing tail ends once the comb has stayed under -90 dBFS this long. */
    static constexpr float silenceLevel = 3.1622777e-5f;   // -90 dBFS
    static constexpr double silenceSeconds = 0.01;

    /**
        Once the amp envelope has ended, the comb fades by this much per second (on top of its own
        decay), so even a 98% comb on a 20 Hz note has fallen from full scale to -90 dBFS within
        about 1.7 s: the voice ends within RELEASE + 2 s. The return is inside the loop, so the fade
        is a fixed loss per trip (setTailLoss()), not a gain that keeps falling: until v1.18.2 it
        was, each trip multiplied it in again, and the ring died 5 to 7 times too soon. (A 98% comb
        on its own loses only 0.18 dB a period, about 7 s at 65 Hz.)
    */
    static constexpr double tailFadeDbPerSecond = 60.0;

    /** The longest the comb can ring on after the amp envelope ends: it fades from at most +6 dBFS
        to the -90 dBFS at which the voice ends, a trip at a time (so up to one longest delay later),
        then the 10 ms of quiet it waits for. The processor adds this to the tail it reports while
        -> DELAY is on. */
    static constexpr double maxTailSeconds = (6.0 + 90.0) / tailFadeDbPerSecond
                                           + (double) FeedbackSettings::maxTune / lowestPeriodHz + silenceSeconds;

    //==============================================================================
    /** Allocates the delay line for this rate (message thread, audio stopped) and clears everything. */
    void prepare (double newSampleRate)
    {
        const auto longest = (size_t) std::ceil (newSampleRate / lowestPeriodHz * (double) FeedbackSettings::maxTune) + 8;
        size_t size = 1;
        while (size < longest)
            size <<= 1;
        buffer.assign (size, 0.0f);
        mask = (int) size - 1;
        maxDelaySamples = (float) (longest - 8);

        for (auto* s : { &pitch, &fold, &delay, &tune })
            s->reset (newSampleRate, smoothingSeconds);
        snapToSettings();
        dcCoefficient = 1.0f - juce::MathConstants<float>::twoPi * dcBlockerHz / (float) newSampleRate;
        delayGlide = (float) (1.0 - std::exp (-1.0 / (delayGlideSeconds * newSampleRate)));
        fadeStep = 1.0f / (float) juce::jmax (1.0, clearFadeSeconds * newSampleRate);
        silenceSamples = juce::jmax (1, (int) (silenceSeconds * newSampleRate));
        slopeRelease = (float) std::exp (-1.0 / (silenceSeconds * newSampleRate));   // about 10 ms
        pitchLowpass = (float) (1.0 - std::exp (-juce::MathConstants<double>::twoPi * pitchLowpassHz / newSampleRate));
        tailFadePerSample = (float) (-tailFadeDbPerSecond / 20.0 * std::log2 (10.0) / newSampleRate);
        written = (int) size;   // clear() below clears the whole buffer once
        clear();
    }

    /** Once per block: the amounts and TUNE glide to the new settings. */
    void set (const FeedbackSettings& s) noexcept
    {
        settings.pitch = juce::jlimit (-FeedbackSettings::maxAmount, FeedbackSettings::maxAmount, s.pitch);
        settings.fold  = juce::jlimit (-FeedbackSettings::maxAmount, FeedbackSettings::maxAmount, s.fold);
        settings.delay = juce::jlimit (-FeedbackSettings::maxDelayAmount, FeedbackSettings::maxDelayAmount, s.delay);
        settings.tune  = juce::jlimit (FeedbackSettings::minTune, FeedbackSettings::maxTune, s.tune);
        pitch.setTargetValue (settings.pitch);
        fold.setTargetValue (settings.fold);
        delay.setTargetValue (settings.delay);
        tune.setTargetValue (settings.tune);
    }

    /** A silent voice starts a note: the amounts and TUNE jump to their settings. */
    void snapToSettings() noexcept
    {
        pitch.setCurrentAndTargetValue (settings.pitch);
        fold.setCurrentAndTargetValue (settings.fold);
        delay.setCurrentAndTargetValue (settings.delay);
        tune.setCurrentAndTargetValue (settings.tune);
    }

    const FeedbackSettings& getSettings() const noexcept   { return settings; }

    //==============================================================================
    static bool moving (const juce::SmoothedValue<float>& s) noexcept   { return s.isSmoothing() || s.getTargetValue() != 0.0f; }

    bool pitchOn() const noexcept   { return moving (pitch); }
    bool foldOn() const noexcept    { return moving (fold); }
    bool delayOn() const noexcept   { return moving (delay) || fadingOut; }

    /** True while any route is on or gliding, for a source that has PITCH and FOLD (Oscillator, Random) or not. */
    bool isActive (bool phaseSource) const noexcept
    {
        return delayOn() || (phaseSource && (pitchOn() || foldOn())) || fadingOut || outputDcEngaged;
    }

    /**
        Once per render call, before the loop: which routes run in it. The loop reads these
        instead of asking the glides every sample. A route gliding to 0 runs to the end of the
        call (at 0 it adds nothing); the fades and notes that change them happen between calls.
    */
    void beginBlock (bool phaseSource) noexcept
    {
        runPitch = phaseSource && pitchOn();
        runFold  = phaseSource && foldOn();
        runDelay = delayOn();
        runOutputDc = outputDcEngaged || runPitch || runFold;
    }

    bool pitchRuns() const noexcept      { return runPitch; }
    bool foldRuns() const noexcept       { return runFold; }
    bool delayRuns() const noexcept      { return runDelay; }
    bool outputDcRuns() const noexcept   { return runOutputDc; }

    //==============================================================================
    /**
        Forgets the loop: the tap, the DC blockers, the delay line (only what was written since
        the last clear), the fade and the silence count, and (unless keepOutputDc) the output's
        DC blocker. A new note on a silent voice, and the end of a voice's tail.
    */
    void clear (bool keepOutputDc = false) noexcept
    {
        const int toClear = std::min (written, (int) buffer.size());
        for (int i = 0; i < toClear; ++i)
            buffer[(size_t) i] = 0.0f;
        written = 0;
        writeIndex = 0;
        tap = 0.0f;
        shapedTap = 0.0f;
        previousShapedTap = 0.0f;
        pitchSmoothed = 0.0f;
        pitchDc = foldDc = delayDc = {};
        if (! keepOutputDc)
        {
            outputDc = {};
            outputDcEngaged = false;
        }
        lastPitchOffset = 0.0f;
        pitchSlope = 0.0f;
        gain = 1.0f;
        fadingOut = false;
        fadingIn = false;
        clearWhenFaded = false;
        quietSamples = 0;
        lastReturn = 0.0f;
        tailGain = 1.0f;
        tailing = false;
        if (snapWhenCleared)
            delaySamples = targetDelay;
        snapWhenCleared = false;
    }

    /** The amp envelope has ended and the comb rings on: from now it fades (tailFadeDbPerSecond). */
    void beginTail() noexcept
    {
        tailing = true;
        setTailLoss();
    }

    /** A note starts on a voice whose loop sounds: fade it out over 2 ms, clear it, then fade the routes back in. */
    void fadeOutAndClear() noexcept
    {
        fadingOut = true;
        clearWhenFaded = true;
    }

    /** A hard stop (a stolen voice, all sound off): the loop fades out over 2 ms and is then cleared. */
    void fadeOut() noexcept   { fadeOutAndClear(); }

    /** True while the loop is fading out before a clear. */
    bool isFadingOut() const noexcept   { return fadingOut; }

    //==============================================================================
    // Per sample, in this order: beginSample(), then the routes the voice runs, then push().

    /**
        v1.16.5 LFO FEEDBACK: beginSample(), then each route's amount this sample scaled by
        `lfoScale` (1 + LFO x depth, 0..2, ModulationBlock::feedbackScale) and clamped to its
        range. A route at 0 stays 0, and isActive() never sees the scale, so a route that is off
        stays skipped. The voice calls this only while LFO FEEDBACK is not 0.
    */
    void beginSample (float lfoScale) noexcept
    {
        beginSample();
        const float scale = juce::jmax (0.0f, lfoScale);
        pitchNow = juce::jlimit (-FeedbackSettings::maxAmount, FeedbackSettings::maxAmount, pitchNow * scale);
        foldNow  = juce::jlimit (-FeedbackSettings::maxAmount, FeedbackSettings::maxAmount, foldNow * scale);
        delayNow = juce::jlimit (-FeedbackSettings::maxDelayAmount, FeedbackSettings::maxDelayAmount, delayNow * scale);
    }

    /** The three amounts this sample, after any LFO FEEDBACK (for tests). */
    float getPitchAmount() const noexcept   { return pitchNow; }
    float getFoldAmount() const noexcept    { return foldNow; }

    /** Advances the glides and shapes the tap for the routes that read it this sample. */
    void beginSample() noexcept
    {
        pitchNow = pitch.getNextValue();
        foldNow  = fold.getNextValue();
        delayNow = delay.getNextValue();
        tuneNow  = tune.getNextValue();

        if (fadingOut)
        {
            gain -= fadeStep;
            if (gain <= 0.0f)
            {
                gain = 0.0f;
                if (clearWhenFaded)
                {
                    clear (true);     // gain back to 1 (the output's DC blocker runs on) ...
                    gain = 0.0f;      // ... but the routes fade back in from 0
                    fadingIn = true;
                }
            }
        }
        else if (fadingIn)
        {
            gain += fadeStep;
            if (gain >= 1.0f)
            {
                gain = 1.0f;
                fadingIn = false;
            }
        }

        if (runPitch || runFold)   // only they read it (the delay shapes what it reads back)
        {
            previousShapedTap = shapedTap;
            shapedTap = softClip (tap * (1.0f / tapScale));
        }
    }

    /**
        -> PITCH: the phase offset this sample, in cycles. oscillatorStep is the oscillator's own
        phase step (cycles per sample) at the pitch it plays now: the offset never falls faster
        than 0.9 of it (maxBackwardSlew).
    */
    float pitchOffset (float oscillatorStep) noexcept
    {
        // The mean of the last two taps (as the DX7's operator feedback): a zero at Nyquist, so the
        // one-sample loop cannot break into the period-2 oscillation that turns self-FM to noise.
        // @code fbPitch=pitchNow
        const float averaged = 0.5f * (shapedTap + previousShapedTap);
        pitchSmoothed += pitchLowpass * (averaged - pitchSmoothed);
        float offset = gain * pitchNow * pitchPeakCycles * pitchDc.process (pitchSmoothed, dcCoefficient);
        offset = std::max (offset, lastPitchOffset - maxBackwardSlew * oscillatorStep);
        // @end
        // How fast the offset moves, for CUSTOM's table choice: the largest recent change, held
        // and let go over about 10 ms (the tap is the voice's own, band-limited output).
        pitchSlope = std::max (std::abs (offset - lastPitchOffset), pitchSlope * slopeRelease);
        lastPitchOffset = offset;
        return offset;
    }

    /**
        The voice's DC blocker (10 Hz, as the routes'), on its output after the tap, before pan.
        -> PITCH and -> FOLD can put DC into the voice that no route's blocker sees: an oscillator
        read at an offset that follows its own output 1.5 samples late is no longer symmetric
        (about -11 dB of DC at C7), and with RES near 100% the filter, whose damping follows the
        level, turns some of what the routes add into DC (measured up to -40 dBFS). The voice
        runs its output through this from the first sample either route runs until the note
        ends (so it never switches off mid-note, which would step by the DC it holds). It is
        after the tap, so the loops, and the comb's tuning, do not see it.
    */
    float blockOutputDc (float x) noexcept
    {
        outputDcEngaged = true;
        return outputDc.process (x, dcCoefficient);
    }

    /** The largest change of pitchOffset() lately, cycles per sample (PhaseModulation::maxSlope). */
    float pitchOffsetSlope() const noexcept   { return pitchSlope; }

    /** -> FOLD: the factor the fold's DRIVE is multiplied by this sample (the fold clamps the result to 1..10). */
    // @code fbFold=foldNow
    float foldScale() noexcept
    {
        return 1.0f + gain * foldNow * foldDc.process (shapedTap, dcCoefficient);
    }
    // @end

    /**
        -> DELAY: the comb's return this sample, to add to the voice after the amp envelope.
        Call setDelayTarget() first on the note's first sample (and every few samples after).
    */
    float delayReturn() noexcept
    {
        // @code fbDelay=delayNow
        delaySamples += delayGlide * (targetDelay - delaySamples);
        const float read = readDelay (delaySamples);
        const float out = tailGain * gain * delayNow * tapScale * delayDc.process (softClip (read * (1.0f / tapScale)), dcCoefficient);
        // @end
        if (tailing)
            tailGain += delayGlide * (tailLoss - tailGain);   // the loss per trip comes in over 5 ms: no step
        lastReturn = out;
        return out;
    }

    /** The voice's output this sample: the tap the routes read next sample (and the delay line's input). */
    void push (float out) noexcept
    {
        tap = out;
        buffer[(size_t) writeIndex] = out;
        writeIndex = (writeIndex + 1) & mask;
        if (written < (int) buffer.size())
            ++written;
    }

    //==============================================================================
    /**
        The delay the comb should have, in samples, for a pitch period of `periodSamples`
        (the voice's pitch as it sounds now) times the gliding TUNE. `correction` (samples) is
        added: the voice uses it for the phase the loop's filters add at the comb's lowest
        peak, so the peaks land on the note (see loopCorrection()).
    */
    // @code fbTune=tuneNow
    void setDelayTarget (float periodSamples, float correction) noexcept
    {
        targetDelay = juce::jlimit (minDelaySamples, maxDelaySamples, periodSamples * tuneNow + correction);
        if (tailing)
            setTailLoss();
    }
    // @end

    /** Jumps the delay to its target (a note on a silent voice). While the last note's comb is
        still fading out it waits for the clear: moving the tap under the ring would click. */
    void snapDelay() noexcept
    {
        if (fadingOut)
            snapWhenCleared = true;
        else
            delaySamples = targetDelay;
    }

    /** TUNE as it glides now. */
    float getTune() const noexcept   { return tuneNow; }

    /** The DELAY amount as it glides now (its sign decides where the comb's lowest peak is). */
    float getDelayAmount() const noexcept   { return delayNow; }

    /**
        The phase the DC blocker (a one-pole high-pass) adds at `omega` radians per sample, in
        radians (positive: a lead). The loop's delay is lengthened by lead / omega so the comb's
        peak at omega stays on it.
    */
    double dcBlockerLead (double omega) const noexcept
    {
        const double r = (double) dcCoefficient;
        return 0.5 * (juce::MathConstants<double>::pi - omega) - std::atan2 (r * std::sin (omega), 1.0 - r * std::cos (omega));
    }

    //==============================================================================
    /**
        The voice's tail after the amp envelope has ended (the comb rings on): counts the
        samples the comb has stayed under -90 dBFS; true once that has lasted 10 ms.
    */
    bool tailHasEnded (float voiceOut) noexcept
    {
        if (std::abs (lastReturn) < silenceLevel && std::abs (voiceOut) < silenceLevel)
            ++quietSamples;
        else
            quietSamples = 0;
        return quietSamples >= silenceSamples;
    }

    /**
        tanh (x) to within 1e-6 for |x| < 3 and 1e-4 up to 4.97 (Lambert's continued fraction to
        x^7 / x^6, which reaches 0.9999994 there), then exactly +-1: odd, monotonic and bounded, for a fraction of std::tanh's cost.
    */
    static float softClip (float x) noexcept
    {
        constexpr float limit = 4.97f;
        const float c = juce::jlimit (-limit, limit, x);
        const float x2 = c * c;
        const float y = c * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2)))
                      / (135135.0f + x2 * (62370.0f + x2 * (3150.0f + x2 * 28.0f)));
        return juce::jlimit (-1.0f, 1.0f, y);
    }

private:
    /** The gain one trip round the loop needs for the ring to fall tailFadeDbPerSecond. */
    void setTailLoss() noexcept   { tailLoss = std::exp2 (tailFadePerSample * targetDelay); }

    struct DcBlocker
    {
        float in = 0.0f, out = 0.0f;
        float process (float x, float coefficient) noexcept
        {
            out = x - in + coefficient * out;
            in = x;
            return out;
        }
    };

    /** The delay line at `samples` back from the newest sample written, Catmull-Rom between the four nearest. */
    float readDelay (float samples) const noexcept
    {
        // The newest sample written is writeIndex - 1, which is `1` sample back.
        const float position = (float) writeIndex - samples;
        const float whole = std::floor (position);
        const float t = position - whole;
        const int i = (int) whole;
        const float xm1 = buffer[(size_t) ((i - 1) & mask)];
        const float x0  = buffer[(size_t) (i & mask)];
        const float x1  = buffer[(size_t) ((i + 1) & mask)];
        const float x2  = buffer[(size_t) ((i + 2) & mask)];
        const float c1 = 0.5f * (x1 - xm1);
        const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
        const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
        return ((c3 * t + c2) * t + c1) * t + x0;
    }

    FeedbackSettings settings;
    juce::SmoothedValue<float> pitch { 0.0f }, fold { 0.0f }, delay { 0.0f }, tune { FeedbackSettings::defaultTune };
    float pitchNow = 0.0f, foldNow = 0.0f, delayNow = 0.0f, tuneNow = FeedbackSettings::defaultTune;

    std::vector<float> buffer = std::vector<float> (8, 0.0f);   // sized in prepare()
    int mask = 7, writeIndex = 0, written = 0;
    float maxDelaySamples = 4.0f;
    float targetDelay = minDelaySamples, delaySamples = minDelaySamples, delayGlide = 1.0f;

    float tap = 0.0f, shapedTap = 0.0f, previousShapedTap = 0.0f, lastReturn = 0.0f;
    DcBlocker pitchDc, foldDc, delayDc, outputDc;
    bool outputDcEngaged = false;   // blockOutputDc() has run since the last clear()
    bool runPitch = false, runFold = false, runDelay = false, runOutputDc = false;   // this call (beginBlock())
    float dcCoefficient = 0.9986f;
    float lastPitchOffset = 0.0f, pitchSlope = 0.0f, pitchSmoothed = 0.0f, pitchLowpass = 1.0f;
    float slopeRelease = 0.998f;

    float gain = 1.0f, fadeStep = 1.0f;
    bool fadingOut = false, fadingIn = false, clearWhenFaded = false;
    int quietSamples = 0, silenceSamples = 441;
    float tailGain = 1.0f, tailLoss = 1.0f;
    float tailFadePerSample = 0.0f;   // log2 of the tail's gain per sample
    bool tailing = false, snapWhenCleared = false;
};
