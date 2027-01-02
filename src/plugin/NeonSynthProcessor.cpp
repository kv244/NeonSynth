// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#include "plugin/NeonSynthProcessor.h"
#include "plugin/NeonSynthVoice.h"
#include "plugin/VoiceAllocator.h"
#include "dsp/Modulation.h"
#include "dsp/Volterra.h"
#include "dsp/Chorus.h"
#include "dsp/Echo.h"
#include "dsp/Reverb.h"
#include "dsp/Chop.h"

/** What the processor renders with, behind the include firewall (v1.17.2): made once, in the
    constructor, so nothing here is allocated on the audio thread; processBlock follows the pointer
    to it once per block, and the per-sample loops are inlined as before. */
struct NeonSynthProcessor::Engine
{
    LimitedSynthesiser synth;
    std::vector<NeonSynthVoice*> voices;    // owned by synth; cached to avoid dynamic_cast per block

    /** The LFO, pitch bend and mod wheel, shared by all voices. */
    Modulation modulation;

    /** CHARACTER, the Volterra stage on the summed voices; skipped while its MIX is 0. */
    VolterraStage character;

    /** v1.15.0 "Space": chorus -> echo (decision D1), then the reverb (v1.15.1). */
    Chorus chorus;
    Echo echo;
    FdnReverb reverb;
};

static_assert (std::tuple_size_v<decltype (NeonSynthProcessor::VoiceView::grainPositions)> == (size_t) NeonSynthVoice::Telemetry::maxShownGrains);
static_assert (std::tuple_size_v<decltype (NeonSynthProcessor::VoiceView::randomLevels)> == (size_t) RandomStepOscillator::numSteps);

namespace
{
    /** The musical time the LFO follows this block (host song position, or free-running). Audio thread. */
    Lfo::Transport lfoTransport (const Parameters& parameters, juce::AudioPlayHead* hostPlayHead);
}

NeonSynthProcessor::NeonSynthProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      engine (std::make_unique<Engine>()),
      router (sequencer, engine->synth),
      apvts (*this, nullptr, "Parameters", Parameters::createParameterLayout())
{
    auto& synth = engine->synth;
    auto& voices = engine->voices;
    for (int i = 0; i < numVoices; ++i)
    {
        voices.push_back (static_cast<NeonSynthVoice*> (synth.addVoice (new NeonSynthVoice())));
        voices.back()->setVoiceIndex (i);
    }

    synth.addSound (new NeonSynthSound());
    midiLearn.setDefaultFile (MidiLearn::defaultFileLocation());   // a new instance starts from the last mapping made

    // By default juce::Synthesiser handles any MIDI event that falls within 32
    // samples of its last render point immediately, so a note could start up to
    // 31 samples early. Splitting on every event keeps keyboard and sequencer
    // notes on their exact sample; the extra sub-blocks only appear when events
    // are dense, and cost little (see docs/DEVELOPMENT.md, "Performance").
    synth.setMinimumRenderingSubdivisionSize (1, true);

    SessionState::loadDefaultPattern (sequencer);   // the session has published the built-in pad already

    // v1.18.2: Record what you play exists only in the Standalone (a plug-in's host records).
    if (wrapperType == wrapperType_Standalone)
        recorder = std::make_unique<Recorder>();

    if (const auto path = MidiLogger::findMidiLogPath (wrapperType); path.isNotEmpty())
        midiLogger.start (MidiLogger::midiLogFileForNewInstance (path));

    startTimerHz (latencyCheckHz);   // CHARACTER's latency follows its MIX (updateLatency)
}

// The session's destructor waits for a sample load still running in the background, before the
// slot it publishes into goes away.
NeonSynthProcessor::~NeonSynthProcessor()
{
    stopTimer();   // the Timer base outlives our members; no tick may arrive mid-teardown
}

void NeonSynthProcessor::updateLatency()
{
    // Changing the latency while the host plays is allowed in VST3; some hosts re-sync their
    // delay compensation then (a short gap). It only changes when MIX crosses 0.
    setLatencySamples (parameters.characterMix->get() > 0.0f ? VolterraStage::latencySamples : 0);
}

double NeonSynthProcessor::getTailLengthSeconds() const
{
    const auto& echo = engine->echo;
    // See the declaration: RELEASE, the hard-stop fade, the comb's ring, the echo's repeats and the room.
    return (double) parameters.release->get() + NeonSynthVoice::hardStopFadeSeconds
         + (parameters.fbDelay->get() != 0.0f ? FeedbackStage::maxTailSeconds : 0.0)
         + (parameters.echoMix->get() > 0.0f ? Echo::tailSeconds (echoSettings(), echo.getEnvelopeLevel()) : 0.0)
         + (parameters.reverbMix->get() > 0.0f ? FdnReverb::tailSeconds (reverbSettings()) : 0.0);
}

const Modulation& NeonSynthProcessor::getModulation() const noexcept
{
    return engine->modulation;
}

float NeonSynthProcessor::getEchoDelayMs() const noexcept
{
    const double bpm = lastBlockBpm.load (std::memory_order_relaxed);
    return (float) (Echo::delaySeconds (echoSettings(), bpm > 0.0 ? bpm : (double) parameters.seqTempo->get()) * 1000.0);
}

void NeonSynthProcessor::reset()
{
    auto& synth = engine->synth;
    auto& voices = engine->voices;
    auto& modulation = engine->modulation;
    auto& character = engine->character;
    auto& chorus = engine->chorus;
    auto& echo = engine->echo;
    auto& reverb = engine->reverb;
    // Repeating a render from here gives the same grains (hosts call this before offline renders).
    for (auto* v : voices)
        v->resetSeeds();
    router.restartDraws();            // and the same chance steps and ARP Random notes
    synth.forgetLastKeyboardNote();   // nor does the first note glide from before the reset
    modulation.reset();   // LFO phase 0, bend and wheel centred
    character.reset();    // CHARACTER's memory and filters start from silence
    chorus.reset();       // the effects' delay lines are cleared (decision D8)
    echo.reset();
    reverb.reset();
}

void NeonSynthProcessor::releaseResources()
{
    session.getSampleSlot().setAudioRunning (false);   // nothing reads the sample while stopped: replaced ones can be freed now
    if (recorder != nullptr)
        recorder->audioStopped();   // v1.18.2: a take being recorded ends with the audio
}

void NeonSynthProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    auto& synth = engine->synth;
    auto& voices = engine->voices;
    auto& modulation = engine->modulation;
    auto& character = engine->character;
    auto& chorus = engine->chorus;
    auto& echo = engine->echo;
    auto& reverb = engine->reverb;
    synth.setCurrentPlaybackSampleRate (sampleRate);

    for (auto* v : voices)
        v->prepare (sampleRate, samplesPerBlock);

    outputGain.reset (sampleRate, outputGainGlideSeconds);
    outputGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (parameters.gain->get()));
    abTrim.reset (sampleRate, abTrimGlideSeconds);
    abTrim.setCurrentAndTargetValue (abSnapshots.getTrimGain());

    character.setCharacter (parameters.characterType->getIndex());
    character.setMix (parameters.characterMix->get() * 0.01f);
    character.prepare (sampleRate);
    updateLatency();

    chorus.prepare (sampleRate);   // every delay line is allocated here, never while playing
    echo.prepare (sampleRate);
    reverb.prepare (sampleRate);
    effectsScratch.setSize (2, effectsScratchSamples);

    midiLogger.setSampleRate (sampleRate);
    modulation.prepare (sampleRate, samplesPerBlock);

    sequencer.prepare (sampleRate);
    router.prepare (samplesPerBlock);

    session.getSampleSlot().setAudioRunning (true);
    if (recorder != nullptr)
        recorder->audioStarting (sampleRate);
}

void NeonSynthProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    auto& synth = engine->synth;
    auto& voices = engine->voices;
    auto& modulation = engine->modulation;
    auto& character = engine->character;
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();

    // The plugin has no input bus: the buffer arrives with no incoming audio.
    buffer.clear();
    midiLogger.push (midiMessages, samplesProcessed);   // lock-free; formatting/I/O happen elsewhere
    midiLearn.process (midiMessages);   // learnt knobs move their parameters before they are read below
    blockSample = session.getSampleSlot().beginBlock();   // the voices' sample for this block (Sample and Granular sources)

    NeonSynthVoice::Params params;
    params.waveform = parameters.waveform->getIndex();
    params.cutoffHz = parameters.cutoff->get();
    params.filterOn = parameters.filterEnabled->get();
    params.filterMode      = parameters.filterMode->getIndex();
    params.filterResonance = parameters.filterRes->get() * 0.01f;
    params.filterDrive     = parameters.filterDrive->get() * 0.01f;
    params.filterEnvOctaves = parameters.filterEnvAmt->get();
    params.filterEnv        = { parameters.filterAttack->get(), parameters.filterDecay->get(),
                                parameters.filterSustain->get(), parameters.filterRelease->get() };
    params.filterVelOctaves = parameters.filterVel->get();
    params.width    = parameters.width->get();
    params.adsr     = { parameters.attack->get(), parameters.decay->get(),
                        parameters.sustain->get(), parameters.release->get() };

    params.source = (NeonSynthVoice::Source) parameters.source->getIndex();
    params.sample = blockSample;
    params.sampleSettings = { parameters.smpRoot->get(), parameters.smpStart->get(), parameters.smpLoop->getIndex(),
                              parameters.smpLoopStart->get(), parameters.smpLoopEnd->get(), parameters.smpXfade->get() * 0.001f };
    params.grainSettings  = { parameters.grPos->get(), parameters.grScan->get(), parameters.grSize->get() * 0.001f,
                              parameters.grDensity->get(), parameters.grSpray->get(), parameters.grJitter->get(),
                              parameters.grSizeSpread->get() * 0.01f, parameters.grPanSpread->get() * 0.01f,   // v1.16.5: % to 0..1
                              parameters.grFreeze->get(), parameters.grScanSync->get() };
    params.chop = { chopDepths.load (std::memory_order_relaxed), parameters.chopComb->get(), parameters.chopOvertone->get() * 0.01f };
    params.sculpt = { parameters.noiseLevel->get() * 0.01f, parameters.foldDrive->get(), parameters.foldMix->get() * 0.01f };
    params.glideSeconds = parameters.glide->get() * 0.001f;   // GLIDE, ms to seconds
    params.naive      = parameters.naive->get();
    params.custom     = parameters.custom->get();
    params.harmonics  = parameters.harmonics->get();
    params.wavetables = &fourier.acquireForAudio();            // lock-free; the newest finished tables
    params.ringFm = { parameters.ringRatio->get(), parameters.ringHz->get(), parameters.ringTrack->get(),
                      parameters.ringMix->get() * 0.01f, parameters.fmIndex->get() };
    params.feedback = { parameters.fbPitch->get() * 0.01f, parameters.fbFold->get() * 0.01f,     // % to -1..1
                        parameters.fbDelay->get() * 0.01f, parameters.fbTune->get() };
    params.pitchEnv = { parameters.pitchEnvAmount->get(), parameters.pitchEnvDecay->get() * 0.001f };   // ms to seconds
    params.ampVelSensitivity = parameters.ampVel->get() * 0.01f;   // v1.16.1: % to 0..1
    params.fmVelIndex        = parameters.fmVel->get();
    params.foldVelDrive      = parameters.foldVel->get();
    params.pitchVelSemitones = parameters.pitchVel->get();
    params.feedbackVel       = parameters.feedbackVel->get() * 0.01f;   // % to -1..1
    params.aftertouch = { parameters.atCutoff->get(), parameters.atAmp->get() * 0.01f,   // v1.16.2: % to 0..1
                          parameters.atVibrato->get() };

    // Modulation: the LFO, pitch bend and the mod wheel, worked out once for all voices.
    // Bend and wheel are read from the incoming MIDI, with their sample positions, so they reach
    // every voice (keyboard and sequencer notes alike) on the right sample.
    Modulation::Settings modSettings;
    modSettings.lfo = { (Lfo::Shape) parameters.lfoShape->getIndex(), parameters.lfoRate->get(),
                        parameters.lfoSync->get(), (Lfo::Division) parameters.lfoDivision->getIndex() };
    modSettings.lfoPitchSemitones  = parameters.lfoPitch->get();
    modSettings.lfoCutoffOctaves   = parameters.lfoCutoff->get();
    modSettings.lfoAmp             = parameters.lfoAmp->get() * 0.01f;
    modSettings.bendRangeSemitones = parameters.bendRange->get();
    modSettings.vibratoCents       = parameters.vibrato->get();
    modSettings.touchVibrato       = parameters.atVibrato->get() != 0.0f;   // the voices need the vibrato's sine
    modSettings.lfoFeedback        = parameters.lfoFeedback->get() * 0.01f;  // v1.16.5: % to -1..1, LFO -> FEEDBACK
    modulation.setSettings (modSettings);
    synth.setVoiceLimit (parameters.voiceCount->get());   // new notes use only the first N voices
    synth.setMonoLegato (parameters.legato->get() && parameters.voiceCount->get() == 1);   // LEGATO is MONO only
    modulation.handleMidi (midiMessages, numSamples);
    const auto transport = lfoTransport (parameters, getPlayHead());
    const auto modulationBlock = modulation.render (numSamples, transport);
    params.grainClock = transport;   // SCAN SYNC: the LFO's tempo and bar lines

    // Every voice shares the same settings and modulation.
    for (auto* v : voices)
    {
        v->setParameters (params);
        v->setModulation (modulationBlock);
    }

    // Voice assignment is automatic: juce::Synthesiser reads each note-on in
    // midiMessages, picks a free voice (stealing one if all 16 are busy)
    // and calls its startNote() with that note number and velocity.

    // Voices render straight into 'buffer', so any host block size is safe.
    // The synth plays the keyboard (filtered by the sequencer mode) plus the sequencer.
    const bool sequencerWasStopped = sequencer.getCurrentStep() < 0;   // v1.18.2: a take can start with the sequencer
    const auto& playMidi = router.buildPlayMidi (midiMessages, numSamples, routerControls(), getPlayHead());
    updateHeardTap();   // v1.17.3: read only, the audio is the same with or without it
    synth.renderNextBlock (buffer, playMidi, 0, numSamples);

    // CHARACTER, on the summed voices. At MIX 0 it is not run at all, so the output is
    // v1.12's, sample for sample, with no latency.
    character.setCharacter (parameters.characterType->getIndex());
    character.setMix (parameters.characterMix->get() * 0.01f);
    if (character.isActive())
        character.process (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), numSamples);

    modulation.applyAmplitude (buffer, numSamples);   // the LFO's tremolo, on the summed voices

    // The effects, GAIN and the soft clipper. With every MIX at 0 this is v1.14's GAIN
    // and clipper, sample for sample.
    updateEffects (transport.bpm);
    // @code gain=parameters.gain->get()
    outputGain.setTargetValue (juce::Decibels::decibelsToGain (parameters.gain->get()));
    renderOutputStage (buffer, numSamples);
    // @end

    // v1.18.2: A/B compare's loudness match (state/AbSnapshots.h): one atomic read, a glide.
    abTrim.setTargetValue (abSnapshots.getTrimGain());
    if (abTrim.isSmoothing() || ! juce::exactlyEqual (abTrim.getTargetValue(), 1.0f))
        abTrim.applyGain (buffer, numSamples);

    pushScope (buffer.getReadPointer (0),
               buffer.getReadPointer (buffer.getNumChannels() > 1 ? 1 : 0),   // mono bus: L == R
               numSamples);
    if (recorder != nullptr)   // v1.18.2, Standalone: copies exactly what goes to the device
        recorder->process (buffer.getReadPointer (0), buffer.getReadPointer (buffer.getNumChannels() > 1 ? 1 : 0),
                           numSamples, playMidi, sequencerWasStopped && sequencer.getCurrentStep() >= 0);
    publishVoiceViews();
    samplesProcessed += numSamples;
}

void NeonSynthProcessor::updateEffects (double bpm) noexcept
{
    auto& chorus = engine->chorus;
    auto& echo = engine->echo;
    auto& reverb = engine->reverb;
    chorus.setSettings ({ parameters.chorusRate->get(), parameters.chorusDepth->get() * 0.01f, parameters.chorusMix->get() * 0.01f });
    echo.setSettings (echoSettings(), bpm);
    reverb.setSettings (reverbSettings());
    lastBlockBpm.store (bpm, std::memory_order_relaxed);
}

ReverbSettings NeonSynthProcessor::reverbSettings() const noexcept
{
    return { parameters.reverbSize->get() * 0.01f, parameters.reverbDamping->get() * 0.01f, parameters.reverbMix->get() * 0.01f };
}

EchoSettings NeonSynthProcessor::echoSettings() const noexcept
{
    return { parameters.echoSync->get(), parameters.echoDivision->getIndex(), parameters.echoTime->get(),
             parameters.echoFeedback->get() * 0.01f, parameters.echoTone->get(), parameters.echoPingPong->get(),
             parameters.echoMix->get() * 0.01f };
}

bool NeonSynthProcessor::effectsActive() const noexcept
{
    const auto& e = *engine;
    return e.chorus.isActive() || e.echo.isActive() || e.reverb.isActive();
}

void NeonSynthProcessor::renderOutputStage (juce::AudioBuffer<float>& buffer, int numSamples) noexcept
{
    if (! effectsActive())
    {
        // v1.14's end of the chain, unchanged.
        outputGain.applyGain (buffer, numSamples);
        softClipChannels (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), numSamples);
        return;
    }

    auto& chorus = engine->chorus;
    auto& echo = engine->echo;
    auto& reverb = engine->reverb;
    const auto runEffects = [&chorus, &echo, &reverb] (float* left, float* right, int n)
    {
        if (chorus.isActive())
            chorus.process (left, right, n);
        if (echo.isActive())
            echo.process (left, right, n);
        if (reverb.isActive())
            reverb.process (left, right, n);
    };

    if (buffer.getNumChannels() >= 2)
    {
        auto* const* channels = buffer.getArrayOfWritePointers();
        runEffects (channels[0], channels[1], numSamples);
        outputGain.applyGain (buffer, numSamples);
        softClipChannels (channels, buffer.getNumChannels(), numSamples);
        return;
    }

    // A mono bus (the Standalone on a one-channel device): the effects run in stereo on a copy,
    // then GAIN and the clipper, and the bus gets the mean of the two sides (decision D9).
    auto* mono = buffer.getWritePointer (0);
    auto* const* pair = effectsScratch.getArrayOfWritePointers();
    for (int start = 0; start < numSamples; start += effectsScratchSamples)
    {
        const int n = juce::jmin (effectsScratchSamples, numSamples - start);
        std::copy (mono + start, mono + start + n, pair[0]);
        std::copy (mono + start, mono + start + n, pair[1]);
        runEffects (pair[0], pair[1], n);
        outputGain.applyGain (effectsScratch, n);
        softClipChannels (pair, 2, n);
        for (int i = 0; i < n; ++i)
            mono[start + i] = 0.5f * (pair[0][i] + pair[1][i]);
    }
}

void NeonSynthProcessor::softClipChannels (float* const* channels, int numChannels, int numSamples) noexcept
{
    // Headroom: 16 full-velocity voices can sum to about +12 dBFS. The soft
    // clipper keeps the output under -1 dBFS and is bit-transparent below -6 dBFS.
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* samples = channels[ch];
        for (int i = 0; i < numSamples; ++i)
            samples[i] = softClip (samples[i]);
    }
}

void NeonSynthProcessor::pushScope (const float* left, const float* right, int numFrames) noexcept
{
    int i = 0;
    scopeFifo.write (numFrames).forEach ([&] (int index)
    {
        scopeRing[2 * (size_t) index]     = left[i];
        scopeRing[2 * (size_t) index + 1] = right[i];
        ++i;
    });
}

void NeonSynthProcessor::updateHeardTap() noexcept
{
    const auto& voices = engine->voices;
    const bool wanted = heardWishes.load (std::memory_order_relaxed) != 0;
    if (wanted != heardTapGiven)
    {
        for (auto* v : voices)
            v->setHeardTap (wanted ? &heardCycle : nullptr);
        heardTapGiven = wanted;
    }
    if (! wanted)
    {
        heardCycle.setOwner (-1);
        return;
    }

    // The lowest sounding Oscillator or Random voice as the block starts; with none, the first
    // such voice to render in the block claims the tap (a note that starts in this block).
    int chosen = -1;
    float lowestHz = 0.0f;
    for (size_t i = 0; i < voices.size(); ++i)
    {
        const float hz = voices[i]->heardPitchHz();
        if (hz > 0.0f && (chosen < 0 || hz < lowestHz))
        {
            chosen = (int) i;
            lowestHz = hz;
        }
    }
    heardCycle.setOwner (chosen);
}

void NeonSynthProcessor::publishVoiceViews() noexcept
{
    auto& voices = engine->voices;
    for (size_t i = 0; i < voices.size() && i < voiceViews.size(); ++i)
    {
        const auto t = voices[i]->getTelemetry();
        auto& v = voiceViews[i];
        v.active         .store (t.active,          std::memory_order_relaxed);
        v.level          .store (t.level,           std::memory_order_relaxed);
        v.frequencyHz    .store (t.frequencyHz,     std::memory_order_relaxed);
        v.secondsSinceOn .store (t.secondsSinceOn,  std::memory_order_relaxed);
        v.secondsSinceOff.store (t.secondsSinceOff, std::memory_order_relaxed);
        v.samplePosition .store (t.samplePosition,  std::memory_order_relaxed);
        for (size_t g = 0; g < v.grainPositions.size(); ++g)
        {
            v.grainPositions[g].store ((int) g < t.numGrains ? t.grainPositions[g] : -1.0f, std::memory_order_relaxed);
            v.grainPans[g]     .store ((int) g < t.numGrains ? t.grainPans[g]  : 0.0f, std::memory_order_relaxed);
            v.grainSizes[g]    .store ((int) g < t.numGrains ? t.grainSizes[g] : 0.0f, std::memory_order_relaxed);
        }
        v.grainHead.store (t.grainHead, std::memory_order_relaxed);
        v.playingRandom.store (t.playingRandom, std::memory_order_relaxed);
        v.note         .store (t.note,          std::memory_order_relaxed);
        if (t.playingRandom)
            for (size_t k = 0; k < v.randomLevels.size(); ++k)
                v.randomLevels[k].store (t.randomLevels[k], std::memory_order_relaxed);
    }
}

int NeonSynthProcessor::drainScope (float* destLeft, float* destRight, int maxFrames) noexcept
{
    int i = 0;
    scopeFifo.read (juce::jmin (maxFrames, scopeFifo.getNumReady())).forEach ([&] (int index)
    {
        destLeft[i]  = scopeRing[2 * (size_t) index];
        destRight[i] = scopeRing[2 * (size_t) index + 1];
        ++i;
    });
    return i;
}

bool NeonSynthProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

//==============================================================================
// Step sequencer

void NeonSynthProcessor::setSequencerStep (int index, const StepSequencer::Step& step)
{
    // Message thread: the step grid's mouse handlers call this (and tests, from their main thread),
    // so the host can be told here directly.
    sequencer.setStep (index, step);
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}

void NeonSynthProcessor::setSequencerPattern (const StepSequencer::Pattern& pattern)
{
    // The pattern tools, undo and ENTER change several steps at once; the host is told
    // once, not once per step. Message thread, like setSequencerStep().
    bool changed = false;
    for (int i = 0; i < StepSequencer::numSteps; ++i)
    {
        if (! (sequencer.getStep (i) == pattern[(size_t) i]))
        {
            sequencer.setStep (i, pattern[(size_t) i]);
            changed = true;
        }
    }
    if (changed)
        updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}

namespace
{
Lfo::Transport lfoTransport (const Parameters& parameters, juce::AudioPlayHead* hostPlayHead)
{
    // A playing host sets the LFO's phase from its song position (when SYNC is on); otherwise the
    // LFO free-runs, at the host's tempo when there is one, else at the Sequencer Tempo parameter.
    Lfo::Transport transport;
    transport.bpm = (double) parameters.seqTempo->get();

    if (hostPlayHead != nullptr)
    {
        if (const auto position = hostPlayHead->getPosition(); position.hasValue())
        {
            if (const auto bpm = position->getBpm(); bpm.hasValue())
                transport.bpm = *bpm;

            // The bar divisions follow the host's time signature (4/4 gives 4 beats,
            // exactly as before); Lfo::render() falls back to 4/4 for a signature that makes no sense.
            if (const auto signature = position->getTimeSignature(); signature.hasValue() && signature->numerator > 0 && signature->denominator > 0)
                transport.beatsPerBar = 4.0 * (double) signature->numerator / (double) signature->denominator;

            if (const auto ppq = position->getPpqPosition(); ppq.hasValue() && position->getIsPlaying())
            {
                transport.hostPlaying = true;
                transport.ppq = *ppq;

                if (const auto barStart = position->getPpqPositionOfLastBarStart(); barStart.hasValue())
                {
                    transport.hasBarStart = true;
                    transport.barStartPpq = *barStart;
                }
            }
        }
    }
    return transport;
}
}

MidiRouter::Controls NeonSynthProcessor::routerControls() const noexcept
{
    MidiRouter::Controls controls;
    controls.sequencerOn   = parameters.seqOn->get();
    controls.sequencerMode = (SequencerMode) parameters.seqMode->getIndex();
    controls.hold          = parameters.hold->get();
    controls.sync          = parameters.seqSync->get();
    controls.tempo         = parameters.seqTempo->get();
    controls.rate          = (StepSequencer::Rate) parameters.seqRate->getIndex();
    controls.swing         = parameters.seqSwing->get();
    controls.gate          = parameters.seqGate->get();
    controls.length        = parameters.seqLength->get();
    controls.sampleRate    = getSampleRate();
    controls.chord         = (Chord::Type) parameters.chord->getIndex();
    controls.key           = parameters.seqKey->getIndex();
    controls.scale         = (StepSequencer::Scale) parameters.seqScale->getIndex();
    controls.voiceLimit    = parameters.voiceCount->get();
    controls.chordSteps    = parameters.chordSteps->get();
    controls.arp           = (Arpeggiator::Order) parameters.arp->getIndex();
    controls.arpOctaves    = parameters.arpOct->get();
    return controls;
}

//==============================================================================
// CHOP

void NeonSynthProcessor::setChopDepth (int step, int depth) noexcept
{
    if (step < 0 || step >= ChopSettings::stepsPerPattern)
        return;
    auto current = chopDepths.load();
    while (! chopDepths.compare_exchange_weak (current, ChopSettings::withDepth (current, step, depth)))
    {
    }
}

//==============================================================================
// Fourier: the harmonics, the drawn cycle and the spectrum

void NeonSynthProcessor::setHarmonicSpectrum (const HarmonicSpectrum& spectrum)
{
    if (fourier.setSpectrum (spectrum))
        updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}

void NeonSynthProcessor::setCycleDrawing (const std::optional<FourierState::Drawing>& drawing, const HarmonicSpectrum& spectrum)
{
    fourier.setDrawing (drawing);
    fourier.setSpectrum (spectrum);
    updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NeonSynthProcessor();
}
