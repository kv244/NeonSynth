// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

// The voice's work outside the sample loop: preparing, starting and stopping notes,
// taking each block's parameters, and the telemetry for the editor. Since v1.13.0 also the
// per-block code around the loop: renderNextBlock() (which picks the steady or gliding loop),
// endVoice(), setFilterCoefficients(), renderCloud() and settleSampleCopy(). The per-sample loop
// itself (renderSamples<steady>() and everything it calls) stays in NeonSynthVoice.h, so the
// compiler sees it inline without relying on link-time optimisation.

#include "plugin/NeonSynthVoice.h"

// VoiceInfo.h spells out Random's step count for the editor and the processor's voice views,
// which do not include the oscillators (v1.17.2).
static_assert (VoiceInfo::randomSteps == RandomStepOscillator::numSteps);

namespace
{
    // Multipliers that spread a voice index, note or note count over all 32 bits of a seed
    // (Knuth's multiplicative hash, xxHash's second prime, and 40503, about 2^16 divided by the
    // golden ratio, the 16-bit Fibonacci-hashing multiplier), so nearby
    // voices and notes get unrelated random streams.
    constexpr juce::uint32 seedHashA = 2654435761u;
    constexpr juce::uint32 seedHashB = 2246822519u;
    constexpr juce::uint32 seedHashC = 40503u;

    // The hard stop sets the envelope's attack and decay this short; only its release (the fade) is heard.
    constexpr float hardStopAttackDecaySeconds = 0.001f;
}

NeonSynthVoice::Telemetry NeonSynthVoice::getTelemetry() const noexcept
{
    Telemetry t;
    t.active          = adsr.isActive();
    t.level           = t.active ? lastEnvelope : 0.0f;
    t.frequencyHz     = frequencyHz * shownPitchRatio;   // with bend, vibrato and LFO pitch: display only
    t.secondsSinceOn  = (float) ((double) samplesSinceOn / sampleRate);
    t.secondsSinceOff = samplesSinceOff < 0 ? -1.0f : (float) ((double) samplesSinceOff / sampleRate);
    t.samplePosition  = t.active && source == Source::sample && reader.isActive() && ! reader.hasFinished()
                          ? reader.getPosition() : -1.0f;
    t.numGrains       = t.active && cloud.isActive() ? cloud.getGrainPositions (t.grainPositions.data(), Telemetry::maxShownGrains) : 0;
    if (t.numGrains > 0)
        cloud.getGrainPansAndSizes (t.grainPans.data(), t.grainSizes.data(), Telemetry::maxShownGrains);
    t.grainHead       = t.active && cloud.isActive() ? cloud.getHeadPosition() : -1.0f;
    t.playingRandom   = source == Source::random && heardPitchHz() > 0.0f;   // v1.17.3: the voices HEARD can show, comb tails too
    t.note            = t.active ? getCurrentlyPlayingNote() : -1;
    if (t.playingRandom)
        t.randomLevels = randomOscillator.getLevels();
    return t;
}

void NeonSynthVoice::prepare (double newSampleRate, int maxBlockSize)
{
    // Audio is stopped while preparing: let go of any sample still held.
    reader.end();
    fadingReader.end();
    fadingSamplesLeft = 0;
    fadingCopy = false;
    cloud.end();
    resetSeeds();

    sampleRate = newSampleRate;   // (resetSeeds() above also forgets any glide, v1.11.0: its step is per sample)
    adsr.setSampleRate (newSampleRate);
    adsr.reset();
    filterEnvelope.setSampleRate (newSampleRate);
    filterEnvelope.reset();
    oscillator.prepare (newSampleRate);        // CHOP's Overtone glide
    randomOscillator.prepare (newSampleRate);
    sculpt.prepare (newSampleRate);
    ringFm.prepare (newSampleRate);            // MIX and INDEX's glides
    feedbackStage.prepare (newSampleRate);     // allocates the delay line for this rate (200 ms)
    pitchEnvelope.prepare (newSampleRate);
    touch.prepare (newSampleRate);             // the pressure's 20 ms glide; no pressure
    feedbackTail = false;
    feedbackSnapDelay = true;

    filter.prepare (newSampleRate);
    cloudBuffer.assign ((size_t) juce::jmax (1, maxBlockSize), 0.0f);   // the granular source renders a block at a time
    stereoCloud.prepare (newSampleRate, maxBlockSize);                    // PAN SPREAD's side channel, the same size

    level.reset (newSampleRate, levelGlideSeconds);       // 2 ms: a retriggered or stolen voice changes velocity without a click
    level.setCurrentAndTargetValue (level.getTargetValue());

    cutoff.reset (newSampleRate, controlGlideSeconds);       // 20 ms, multiplicative (even in octaves)
    cutoff.setCurrentAndTargetValue (clampCutoff (cutoff.getTargetValue()));
    resonance.reset (newSampleRate, controlGlideSeconds);    // 20 ms, as the cutoff
    resonance.setCurrentAndTargetValue (resonance.getTargetValue());
    drive.reset (newSampleRate, controlGlideSeconds);
    drive.setCurrentAndTargetValue (drive.getTargetValue());
    for (auto* amount : { &filterEnvOctaves, &filterVelOctaves })   // 20 ms: automating them doesn't step the cutoff
    {
        amount->reset (newSampleRate, controlGlideSeconds);
        amount->setCurrentAndTargetValue (amount->getTargetValue());
    }
    modeFade.reset (newSampleRate, filterSwitchSeconds);     // 10 ms crossfade when the mode changes
    modeFade.setCurrentAndTargetValue (1.0f);
    setFilterCoefficients();

    filterMix.reset (newSampleRate, filterSwitchSeconds);    // 10 ms crossfade for the on/off toggle

    pan.reset (newSampleRate, controlGlideSeconds);          // 20 ms so Width changes don't zipper
    pan.setCurrentAndTargetValue (notePan * width);
    updatePanGains (pan.getCurrentValue());
}

void NeonSynthVoice::setParameters (const Params& p) noexcept
{
    adsrParams = p.adsr;
    if (! hardStopping)
        adsr.setParameters (adsrParams);

    oscillator.setWaveform (p.waveform);              // applied at the next cycle boundary
    oscillator.setNaive (p.naive);                    // NAIVE and CUSTOM too; a new set of
    oscillator.setCustom (p.custom, p.harmonics, p.wavetables);   // tables fades in from the old wave
    oscillator.setChop (p.chop);
    randomOscillator.setNaive (p.naive);
    randomOscillator.setChop (p.chop);
    // The knobs; applyVelocity() sets the stages from them and the current note's velocity.
    sculptBase = p.sculpt;
    ringFmBase = p.ringFm;
    feedbackBase = p.feedback;
    pitchEnvBase = p.pitchEnv;
    ampVelSensitivity = p.ampVelSensitivity;
    fmVelIndex = p.fmVelIndex;
    foldVelDrive = p.foldVelDrive;
    pitchVelSemitones = p.pitchVelSemitones;
    feedbackVel = p.feedbackVel;
    applyVelocity();
    touch.set (p.aftertouch);
    cutoff.setTargetValue (clampCutoff (p.cutoffHz));
    filterMix.setTargetValue (p.filterOn ? 1.0f : 0.0f);
    resonance.setTargetValue (juce::jlimit (0.0f, 1.0f, p.filterResonance));
    drive.setTargetValue (juce::jlimit (0.0f, 1.0f, p.filterDrive));
    setFilterMode (juce::jlimit ((int) CytomicSvf::Mode::lowpass, (int) CytomicSvf::Mode::notch, p.filterMode));
    filterEnvelope.setParameters (p.filterEnv);
    filterEnvOctaves.setTargetValue (juce::jlimit (-maxFilterEnvOctaves, maxFilterEnvOctaves, p.filterEnvOctaves));
    filterVelOctaves.setTargetValue (juce::jlimit (0.0f, maxFilterVelOctaves, p.filterVelOctaves));

    // @code width=p.width
    width = p.width;
    pan.setTargetValue (notePan * width);
    // @end

    pendingSource  = p.source;
    blockSample    = p.sample;
    sampleSettings = p.sampleSettings;
    cloud.setSettings (p.grainSettings);
    cloud.setClock (p.grainClock);
    glideSeconds = juce::jmax (0.0f, p.glideSeconds);   // latched by each note that glides
}

void NeonSynthVoice::applyVelocity() noexcept
{
    // Each destination's velocity term is skipped at 0, so with every amount at 0 the knobs
    // pass through untouched and the sound is v1.15's, bit for bit.
    const float v = noteVelocity;

    RingFmSettings ring = ringFmBase;
    // @code fmVel=fmVelIndex
    if (fmVelIndex != 0.0f)
        ring.index = juce::jlimit (0.0f, RingFmSettings::maxIndex, ring.index + fmVelIndex * v);
    ringFm.set (ring);
    // @end

    SculptSettings sculptNow = sculptBase;
    // @code foldVel=foldVelDrive
    if (foldVelDrive != 0.0f)
        sculptNow.foldDrive = juce::jlimit (SculptSettings::minFoldDrive, SculptSettings::maxFoldDrive,
                                            sculptNow.foldDrive + foldVelDrive * v);
    // @end
    sculpt.set (sculptNow);

    // The three routes scale by 1 + FEEDBACK x velocity, never below 0: a route at 0 stays off.
    FeedbackSettings fb = feedbackBase;
    // @code feedbackVel=feedbackVel
    if (feedbackVel != 0.0f)
    {
        const float scale = juce::jmax (0.0f, 1.0f + feedbackVel * v);
        fb.pitch = juce::jlimit (-FeedbackSettings::maxAmount, FeedbackSettings::maxAmount, fb.pitch * scale);
    // @end
        fb.fold  = juce::jlimit (-FeedbackSettings::maxAmount, FeedbackSettings::maxAmount, fb.fold * scale);
        fb.delay = juce::jlimit (-FeedbackSettings::maxDelayAmount, FeedbackSettings::maxDelayAmount, fb.delay * scale);
    }
    feedbackStage.set (fb);

    // Latched by the next note (pitchEnvelope.start() in startNote()).
    pitchEnvSettings = pitchEnvBase;
    // @code pitchVel=pitchVelSemitones
    if (pitchVelSemitones != 0.0f)
        pitchEnvSettings.amountSemitones = juce::jlimit (-PitchEnvelopeSettings::maxAmountSemitones,
                                                         PitchEnvelopeSettings::maxAmountSemitones,
                                                         pitchEnvBase.amountSemitones + pitchVelSemitones * v);
    // @end
}

void NeonSynthVoice::startNote (int midiNote, float velocity, juce::SynthesiserSound*, int)
{
    // A legato step keeps everything sounding and only moves the pitch.
    if (legatoStepPending)
    {
        legatoStepPending = false;
        if (adsr.isActive() && ! hardStopping)
        {
            glideToNote (midiNote);
            return;
        }
    }

    // GLIDE: where the pitch was (the note playing, or the one this voice last played),
    // as an offset in octaves from the new note; the glide starts there. With GLIDE at 0, or on
    // a voice's first note, it is 0 and the note starts exactly at its pitch, as in v1.10.1.
    // The sequencer's notes never glide here: like a 303, a step glides only when the step
    // before it is marked SLIDE (the legato step above), so the other steps keep their attack
    // whatever GLIDE is set to (Julian, 22 Nov 2026). Keyboard notes glide whenever GLIDE > 0.
    // A keyboard note glides from the last keyboard note played: from where this voice's pitch
    // is now if it played that note (so a glide still moving carries on smoothly), otherwise
    // from that note. The first keyboard note has nothing to glide from.
    const bool sequencerNote = isPlayingChannel (StepSequencer::midiChannel) || isPlayingChannel (StepSequencer::stepKeyChannel);   // a step key is a step
    float glideFrom = 0.0f;
    if (glideSeconds > 0.0f && ! sequencerNote && keyboardGlideFrom >= 0)
    {
        const float fromNote = hasGlidePitch && glideBaseNote == keyboardGlideFrom ? currentPitchNote()
                                                                                 : (float) keyboardGlideFrom;
        glideFrom = (fromNote - (float) midiNote) / 12.0f;
    }
    glideBaseNote = midiNote;
    hasGlidePitch = true;
    beginGlide (glideFrom, 0.0f);

    // The note's velocity comes first: applyVelocity() sets the FM, fold, feedback and pitch
    // envelope amounts from it, and the pitch envelope below latches them.
    noteVelocity = juce::jlimit (0.0f, 1.0f, velocity);
    applyVelocity();
    touch.startNote (channelPressureAtStart);   // the key's own pressure starts at 0 (a legato step keeps it)

    // The pitch envelope starts again from AMOUNT (a legato step, above, keeps it
    // running). At AMOUNT 0 it doesn't start, and one still running from the last note ends.
    pitchEnvelope.start (pitchEnvSettings);

    // The note's own pitch; a glide (above) multiplies it towards 1 from where it was.
    frequencyHz     = (float) juce::MidiMessage::getMidiNoteInHertz (midiNote);
    oscillator.setFrequency (frequencyHz, sampleRate);
    randomOscillator.setFrequency (frequencyHz, sampleRate);
    startSource (midiNote);
    samplesSinceOn  = 0;
    samplesSinceOff = -1;

    // A sounding voice (retrigger or steal) glides to its new velocity and
    // pan. A silent voice starts exactly at the current settings: its
    // smoothers stopped advancing when it went quiet, so without the snap a
    // cutoff or filter-toggle change made while it was idle would sweep
    // audibly over the first 10-20 ms of the note.
    notePan = juce::jlimit (-1.0f, 1.0f, (float) (midiNote - panCentreNote) / panSpreadSemitones);
    // VEL -> AMP (v1.16.1): at sensitivity 1 this is the velocity itself, so v1.15's loudness;
    // at 0 every note is equally loud.
    // @code ampVel=ampVelSensitivity
    const float newLevel = ((1.0f - ampVelSensitivity) + ampVelSensitivity * velocity) * voiceGain;
    // @end

    // The filter envelope attacks from its current level, like the amp envelope. Both it and
    // the velocity enter modulatedCutoffHz(): a silent voice sets its coefficients from them
    // below, at once; a sounding one picks them up at the next 16-sample update.
    filterEnvelope.noteOn();

    // Notes don't inherit each other's loop. A sounding loop fades out over 2 ms and
    // is cleared (no click); a silent voice's is cleared at once.
    const bool combRinging = feedbackTail;
    if ((adsr.isActive() || feedbackTail) && (feedbackOn || feedbackTail))
        feedbackStage.fadeOutAndClear();
    else
        feedbackStage.clear();
    feedbackTail = false;
    feedbackDelayCountdown = 0;   // the delay follows the new pitch from the first sample

    if (adsr.isActive())
    {
        level.setTargetValue (newLevel);
        pan.setTargetValue (notePan * width);
    }
    else
    {
        level.setCurrentAndTargetValue (newLevel);
        if (combRinging)
            pan.setTargetValue (notePan * width);   // the last note's comb is fading out where it was: no jump
        else
            pan.setCurrentAndTargetValue (notePan * width);
        updatePanGains (pan.getCurrentValue());
        cutoff.setCurrentAndTargetValue (cutoff.getTargetValue());
        resonance.setCurrentAndTargetValue (resonance.getTargetValue());
        drive.setCurrentAndTargetValue (drive.getTargetValue());
        filterEnvOctaves.setCurrentAndTargetValue (filterEnvOctaves.getTargetValue());
        filterVelOctaves.setCurrentAndTargetValue (filterVelOctaves.getTargetValue());
        modeFade.setCurrentAndTargetValue (1.0f);
        setFilterCoefficients();   // at once, not at the next 16-sample boundary
        filterMix.setCurrentAndTargetValue (filterMix.getTargetValue());
        ringFm.snapToSettings();   // MIX and INDEX too
        feedbackStage.snapToSettings();   // the amounts and TUNE
        feedbackSnapDelay = true;
    }

    if (hardStopping)
    {
        hardStopping = false;
        adsr.setParameters (adsrParams);
    }

    // The envelope attacks from its current level, and the phase and filter state
    // are kept, so retriggering or stealing a sounding voice doesn't click.
    adsr.noteOn();
}

void NeonSynthVoice::stopNote (float, bool allowTailOff)
{
    // The hard stop juce::Synthesiser::startVoice() sends ahead of a legato step.
    if (legatoStepPending && ! allowTailOff)
        return;

    samplesSinceOff = 0;

    if (allowTailOff)
    {
        reader.keyReleased();   // Loop until release: play on to the end
        adsr.noteOff();
        filterEnvelope.noteOff();

        // SUSTAIN 0 with the decay over (v1.18.3): the amp envelope had already reached silence, so
        // the release ends at once and the render loop, which ends a voice, never sees it. End it
        // here; a comb still sounding rings on, as after any other release.
        if (! adsr.isActive() && ! feedbackTail)
        {
            if (feedbackOn && feedbackStage.delayOn())
            {
                feedbackStage.beginTail();
                feedbackTail = true;
            }
            else
            {
                endVoice();
            }
        }
        return;
    }

    // Hard stop (voice stolen, all sound off): 5 ms fade instead of a cut.
    // juce::Synthesiser keeps calling renderNextBlock() on free voices, so the fade still plays.
    // The filter envelope is left as it is: a sweep during a 5 ms fade would only be heard as
    // a click, a stolen voice's next note retriggers it from where it is, and when the fade
    // ends the voice resets it.
    hardStopping = true;
    if (feedbackOn || feedbackTail)
        feedbackStage.fadeOut();   // the comb, after the amp envelope, fades too
    adsr.setParameters ({ hardStopAttackDecaySeconds, hardStopAttackDecaySeconds, 1.0f, (float) hardStopFadeSeconds });
    adsr.noteOff();
    clearCurrentNote();
}

void NeonSynthVoice::setFilterMode (int newMode) noexcept
{
    const auto m = (CytomicSvf::Mode) newMode;
    if (m == mode)
        return;
    previousMode = mode;
    mode = m;
    modeFade.setCurrentAndTargetValue (0.0f);
    modeFade.setTargetValue (1.0f);
}

void NeonSynthVoice::startSource (int midiNote) noexcept
{
    // @code source=pendingSource:index
    auto newSource = pendingSource;
    if (blockSample == nullptr && (newSource == Source::sample || newSource == Source::granular))
        newSource = Source::oscillator;
    // @end

    // Retrigger or steal while the sample sounds: fade the old read position out over
    // 2 ms instead of jumping (whatever the new note plays).
    if (source == Source::sample && reader.isActive() && ! reader.hasFinished() && adsr.isActive())
    {
        reader.swapWith (fadingReader);   // fadingReader now holds the old note and its sample reference
        fadingSamplesLeft = fadingSamplesTotal = juce::jmax (1, (int) (sampleCrossfadeSeconds * sampleRate));
    }
    fadingCopy = false;   // the new note starts at full level, whatever was fading

    source = newSource;
    ++noteCounter;

    if (source == Source::sample)
        reader.begin (blockSample, midiNote, sampleRate, sampleSettings);
    else
        reader.end();
    sampleNoteFresh = true;

    if (source == Source::granular)
    {
        const auto seed = (juce::uint32) midiNote * seedHashA ^ (juce::uint32) (voiceIndex + 1) * seedHashC
                        ^ (juce::uint32) noteCounter * seedHashB;
        cloud.begin (blockSample, midiNote, sampleSettings.rootNote, sampleRate, cloud.getSettings(), seed);
    }
    else
    {
        cloud.stopSpawning();   // grains still sounding play out
    }
}

void NeonSynthVoice::beginGlide (float fromOctaves, float toOctaves) noexcept
{
    glideTargetOctaves = toOctaves;
    // @code glide=glideSeconds
    if (glideSeconds > 0.0f && fromOctaves != toOctaves)
    {
        glideOctaves = fromOctaves;
        glideStepOctaves = std::abs (toOctaves - fromOctaves) / juce::jmax (1.0f, glideSeconds * (float) sampleRate);
    }
    // @end
    else
    {
        glideOctaves = toOctaves;
    }
    glideRatio = glideOctaves == 0.0f ? 1.0f : std::exp2 (glideOctaves);
}

void NeonSynthVoice::glideToNote (int midiNote) noexcept
{
    beginGlide (glideOctaves, (float) (midiNote - glideBaseNote) / 12.0f);
    notePan = juce::jlimit (-1.0f, 1.0f, (float) (midiNote - panCentreNote) / panSpreadSemitones);   // the pan follows (20 ms smoothing)
    pan.setTargetValue (notePan * width);
    samplesSinceOff = -1;   // a key holds it again (a return to a held key)
}

void NeonSynthVoice::resetSeeds() noexcept
{
    noteCounter = 0;
    randomOscillator.reseed ((juce::uint32) (voiceIndex + 1) * seedHashA);
    sculpt.reseed ((juce::uint32) (voiceIndex + 1) * seedHashB);
    ringFm.resetPhase();   // the carrier starts at phase 0, as on the first render
    feedbackStage.clear(); // and the feedback loop empty
    feedbackTail = false;

    // Forget the last pitch too, so a repeated render's first notes don't glide.
    hasGlidePitch = false;
    glideBaseNote = firstGlideBaseNote;
    glideOctaves = glideTargetOctaves = 0.0f;
    glideRatio = 1.0f;
    pitchEnvelope.reset();
}

bool NeonSynthVoice::canPlaySound (juce::SynthesiserSound* s)
{
    return dynamic_cast<NeonSynthSound*> (s) != nullptr;
}

void NeonSynthVoice::renderNextBlock (juce::AudioBuffer<float>& output, int startSample, int numSamples)
{
    // Where the block stands after this call: a note started before the next call sets its
    // filter coefficients there, with the LFO cutoff of that sample.
    const int nextModulationIndex = startSample + numSamples;

    if (! adsr.isActive() && ! feedbackTail)   // (a comb ringing on keeps the voice)
    {
        modulationIndex = nextModulationIndex;
        return;
    }

    auto* left  = output.getWritePointer (0);
    auto* right = output.getNumChannels() > 1 ? output.getWritePointer (1) : nullptr;

    // The grain cloud renders the whole stretch up front (block-wise is several times
    // cheaper than per sample); the loop below reads it like any other source.
    const bool cloudSounds = cloud.isActive();
    if (cloudSounds)
    {
        // PAN SPREAD: from the first block that needs it until the cloud ends (StereoCloud.h).
        if (! stereoCloud.isOn() && cloud.needsStereo())
            stereoCloud.begin (filter, pan.getCurrentValue());
        else if (stereoCloud.isOn())
            stereoCloud.hold();   // a new cloud while the routing was coming back
        cloud.setVoicePan (pan.getCurrentValue());
        renderCloud (startSample, numSamples);
    }
    else if (stereoCloud.isOn())
    {
        // The cloud has ended (its retiring grains too, after a steal to another source): the
        // voice's own pan comes back over 20 ms; on a mono bus there is no pan to come back.
        if (right == nullptr)
            stereoCloud.end();
        else
            stereoCloud.release();
    }

    // Pitch modulation ended (or never started) with the sample on another copy than
    // the note's own: go back to it. Never happens without pitch modulation.
    if (modulation.pitchRatio == nullptr && ! touchVibratoOn() && ! glideActive() && ! pitchEnvelope.isActive())   // (nor a glide; nor the pitch envelope)
        settleSampleCopy (1.0f, false);

    beginRingFmBlock();   // off (MIX and INDEX at 0) it only notes that

    const bool steady = ! level.isSmoothing() && ! cutoff.isSmoothing() && ! filterMix.isSmoothing() && ! pan.isSmoothing()
                     && ! resonance.isSmoothing() && ! drive.isSmoothing() && ! modeFade.isSmoothing()
                     && ! filterEnvelopeMovesCutoff() && ! filterUpdatePending() && ! touch.moving();
    // The filter envelope advances one step per sample whichever version renders, so its
    // timing never depends on which one ran - also at amount 0, so it is in step if the
    // amount is turned up mid-note. A constant envelope (sustaining, or idle) is skipped:
    // getNextSample() would change nothing, and it stays constant for the whole call (it
    // only starts to move at a note-on or note-off, or with new parameters, all between
    // calls). The gliding version steps it inside its loop, where the coefficient updates
    // read it. The steady version never reads it (it runs only while the envelope is
    // constant or its amount is 0), so it is stepped here, after the loop: the steady
    // loop stays exactly what it was before the filter envelope existed.
    const bool stepFilterEnvelopeAfter = steady && ! filterEnvelope.isConstant();

    const int rendered = stereoCloud.isOn()
        ? (feedbackOn ? (steady ? renderSamples<true, true, true>  (left, right, startSample, numSamples, cloudSounds)
                                : renderSamples<false, true, true> (left, right, startSample, numSamples, cloudSounds))
                      : (steady ? renderSamples<true, false, true>  (left, right, startSample, numSamples, cloudSounds)
                                : renderSamples<false, false, true> (left, right, startSample, numSamples, cloudSounds)))
        : feedbackOn ? (steady ? renderSamples<true, true>  (left, right, startSample, numSamples, cloudSounds)
                               : renderSamples<false, true> (left, right, startSample, numSamples, cloudSounds))
                     : (steady ? renderSamples<true, false>  (left, right, startSample, numSamples, cloudSounds)
                               : renderSamples<false, false> (left, right, startSample, numSamples, cloudSounds));

    if (stereoCloud.isOn() && stereoCloud.hasReleased())
        stereoCloud.end();   // the voice's routing is back: the next block is the mono path

    if (stepFilterEnvelopeAfter && adsr.isActive())   // (a voice that ended has reset it)
        for (int n = 0; n < rendered; ++n)
            filterEnvelope.getNextSample();

    // The gliding version counts down per sample; the steady one skips ahead here.
    if (steady)
        coefficientCountdown = (coefficientCountdown - 1 + coefficientInterval - rendered % coefficientInterval)
                                   % coefficientInterval + 1;

    samplesSinceOn += rendered;
    if (samplesSinceOff >= 0)
        samplesSinceOff += rendered;
    modulationIndex = nextModulationIndex;

    if (rendered > 0)
    {
        sampleNoteFresh = false;
        shownPitchRatio = isPitchModulated() ? pitchRatioAt (startSample + rendered - 1, 0) : 1.0f;
    }
}

void NeonSynthVoice::endVoice() noexcept
{
    if (isVoiceActive())
        clearCurrentNote();
    finishGlide();   // the next note glides from where this one was going
    pitchEnvelope.reset();
    phaseModulating = false;   // FM starts afresh with the next note
    filter.reset();
    filterEnvelope.reset();
    modeFade.setCurrentAndTargetValue (1.0f);
    lastEnvelope = 0.0f;
    reader.end();          // silent now: let go of the sample
    fadingReader.end();
    fadingSamplesLeft = 0;
    fadingCopy = false;
    cloud.end();
    stereoCloud.end();       // the next note is mono again unless PAN SPREAD is up
    feedbackStage.clear();   // the next note starts with an empty loop
    feedbackTail = false;
}

void NeonSynthVoice::beginRingFmBlock() noexcept
{
    ringFmOn = ringFm.isActive();

    // The feedback stage, on while a route is on or gliding (PITCH and FOLD only count
    // on Oscillator and Random). Coming on again mid-note, it starts from an empty loop.
    const bool phaseSource = source == Source::oscillator || source == Source::random;
    const bool feedbackWasOn = feedbackOn;
    feedbackOn = feedbackStage.isActive (phaseSource) || feedbackTail;
    feedbackStage.beginBlock (phaseSource);
    if (feedbackOn && ! feedbackWasOn && ! feedbackTail && ! feedbackStage.isFadingOut())
    {
        feedbackStage.clear();
        feedbackSnapDelay = true;
        feedbackDelayCountdown = 0;
    }

    // FM starting (again) on the oscillators: their last offset is stale, and the new one
    // starts from 0 (INDEX glides up from 0), so they forget it. (So does v1.14's -> PITCH.)
    const bool modulating = ((ringFmOn && ringFm.fmActive()) || (feedbackOn && feedbackStage.pitchOn())) && phaseSource;
    if (modulating && ! phaseModulating)
    {
        oscillator.resetPhaseModulation();
        randomOscillator.resetPhaseModulation();
    }
    phaseModulating = modulating;

    if (ringFmOn)
        ringFm.beginBlock ((double) frequencyHz / sampleRate);   // the note's own pitch; the loop adds the shared pitch ratio
}

void NeonSynthVoice::setFilterCoefficients() noexcept
{
    coefficientCutoffHz  = modulatedCutoffHz();
    coefficientResonance = resonance.getCurrentValue();
    if (coefficientDrive != drive.getCurrentValue())
    {
        coefficientDrive = drive.getCurrentValue();
        driveSettings = CytomicSvf::makeDrive (coefficientDrive);
    }
    filter.setCoefficients (coefficientCutoffHz, CytomicSvf::resonanceToK (coefficientResonance));
    coefficientCountdown = coefficientInterval;
}

void NeonSynthVoice::renderCloud (int firstIndex, int numSamples) noexcept
{
    cloudSamples = juce::jmin (numSamples, (int) cloudBuffer.size());
    float* const side = stereoCloud.isOn() ? stereoCloud.sideBuffer() : nullptr;   // PAN SPREAD: also the side
    cloudSamples = side != nullptr ? juce::jmin (cloudSamples, stereoCloud.capacity()) : cloudSamples;
    // The stereo cloud's grains carry the voice's pan (the voice does not pan them again), so
    // while it glides (WIDTH, a new note's pan: 20 ms) they follow it chunk by chunk, as the
    // mono path's pan follows it sample by sample.
    const bool pitchModulated = isPitchModulated();
    const bool panGlides = side != nullptr && pan.isSmoothing();
    if (! pitchModulated && ! panGlides)
    {
        cloud.setPitchRatio (1.0f);   // grains started under modulation glide back to the note's pitch
        cloud.setBlockSample (firstIndex);
        cloud.render (cloudBuffer.data(), side, cloudSamples);
    }
    else
    {
        for (int done = 0; done < cloudSamples;)
        {
            const int chunk = juce::jmin (cloudChunk, cloudSamples - done);
            cloud.setPitchRatio (pitchModulated ? pitchRatioAt (firstIndex + done, done) : 1.0f);
            if (panGlides)
            {
                auto panThen = pan;   // a copy: the render loop advances the voice's own
                cloud.setVoicePan (panThen.skip (done + chunk / 2 + 1));   // the pan the chunk's middle sample gets
            }
            cloud.setBlockSample (firstIndex + done);
            cloud.render (cloudBuffer.data() + done, side != nullptr ? side + done : nullptr, chunk);
            done += chunk;
        }
    }
    cloudRead = 0;
    if (! cloud.isSounding())
        cloud.end();
}

void NeonSynthVoice::settleSampleCopy (float ratio, bool withHysteresis) noexcept
{
    if (source != Source::sample || ! reader.isActive() || reader.hasFinished())
        return;

    const int wanted = reader.levelFor (ratio, withHysteresis);
    if (wanted == reader.getLevel())
        return;

    if (sampleNoteFresh)
    {
        reader.moveToLevel (wanted);
        return;
    }
    if (fadingSamplesLeft > 0)
        return;

    reader.copyNoteTo (fadingReader);   // the old copy, fading out from where the note is now
    reader.moveToLevel (wanted);
    fadingSamplesLeft = fadingSamplesTotal = juce::jmax (1, (int) (sampleCrossfadeSeconds * sampleRate));
    fadingCopy = true;
}

void NeonSynthVoice::updateFeedbackDelay (int index) noexcept
{
    feedbackDelayCountdown = feedbackDelayInterval;

    // The period of the pitch as it sounds now (glide, bend, vibrato, the LFO), in samples.
    const float ratio = isPitchModulated() ? pitchRatioAt (index, 0) : 1.0f;
    const double hz = juce::jmax (1.0, (double) frequencyHz * (double) ratio);
    const bool negative = feedbackStage.getDelayAmount() < 0.0f;
    const bool lowpassOn = filterMix.getTargetValue() > 0.0f && mode == CytomicSvf::Mode::lowpass;

    // The correction below costs six transcendental functions: worked out again only when
    // something it depends on has moved (a held note at rest never does).
    if (hz != delayCache.hz || feedbackStage.getTune() != delayCache.tune || negative != delayCache.negative
        || lowpassOn != delayCache.lowpassOn || coefficientCutoffHz != delayCache.cutoffHz
        || filter.getK() != delayCache.k || coefficientDrive != delayCache.drive)
    {
        delayCache = { hz, feedbackStage.getTune(), negative, lowpassOn, coefficientCutoffHz, filter.getK(), coefficientDrive, 0.0 };
        const double delay = sampleRate / hz * (double) feedbackStage.getTune();

        // The comb's lowest peak: 1 / delay with a positive amount, half that with a negative one.
        // The loop's filters shift it: the DC blocker leads, the low-pass (when it is on) and the
        // drive's ADAA (half a sample) lag. The delay is corrected by those phases at that peak,
        // so it lands on the pitch; higher peaks are off by less (the phases matter less there).
        const double omega = juce::MathConstants<double>::twoPi / delay * (negative ? 0.5 : 1.0);
        double correction = feedbackStage.dcBlockerLead (omega) / omega;
        if (lowpassOn)
        {
            const double w = std::tan (0.5 * omega) / std::tan (juce::MathConstants<double>::pi * (double) coefficientCutoffHz / sampleRate);
            correction -= std::atan2 ((double) filter.getK() * w, 1.0 - w * w) / omega;
            if (coefficientDrive > 0.0f)
                correction -= 0.5 * driveSettings.blend;
        }
        delayCache.correction = correction;
    }

    feedbackStage.setDelayTarget ((float) (sampleRate / hz), (float) delayCache.correction);
    if (feedbackSnapDelay)
    {
        feedbackStage.snapDelay();
        feedbackSnapDelay = false;
    }
}
