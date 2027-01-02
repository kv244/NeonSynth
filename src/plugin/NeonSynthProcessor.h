// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <array>
#include <memory>
#include "plugin/VoiceInfo.h"
#include "plugin/HeardCycle.h"
#include "plugin/Recorder.h"
#include "plugin/MidiRouter.h"
#include "plugin/MidiLogger.h"
#include "plugin/Parameters.h"
#include "dsp/ChopSettings.h"
#include "sequencer/StepSequencer.h"
#include "state/SessionState.h"
#include "plugin/MidiLearn.h"
#include "state/PresetManager.h"
#include "state/AbSnapshots.h"

// The include firewall (v1.17.2): the voice, the modulation and the effects are only named here.
// They live in NeonSynthProcessor::Engine, defined in NeonSynthProcessor.cpp, so a DSP header is
// compiled by the files that render (and by the tests and views that include it themselves), not
// by every file that includes the processor. A file that uses one of them includes its header.
class Modulation;
struct EchoSettings;
struct ReverbSettings;

/*
    The plugin's processor. v1.11.1 split it by job; it keeps processBlock, the voice views, the
    scope FIFO and the glue between the parts:
      plugin/Parameters       the parameter layout and the typed pointers into the APVTS
      plugin/MidiRouter       the MIDI the synth plays: keyboard, sequencer modes, HOLD, ENTER, the clocks
      plugin/VoiceAllocator   LimitedSynthesiser, the Voices limit and voice stealing
      state/SessionState      saving and restoring the session, and the sample it carries
    From v1.17.2 the voices and every DSP stage it owns are in Engine (NeonSynthProcessor.cpp), behind
    one pointer that processBlock follows once per block; plugin/VoiceInfo.h is what the editor
    knows about a voice.
*/

class NeonSynthProcessor : public juce::AudioProcessor,
                           private juce::Timer
{
public:
    NeonSynthProcessor();
    ~NeonSynthProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    using AudioProcessor::processBlock;   // keep the double-precision overload visible
    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;
    void releaseResources() override;
    void reset() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    juce::AudioProcessorEditor* createEditor() override;   // in gui/NeonSynthEditor.cpp: the processor does not include the editor
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "NeonSynth"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }

    /** Release time plus the 5 ms hard-stop fade (the envelope's release is linear and exact). */
    // How long a voice sounds after its key is released: RELEASE and the hard-stop fade, and while
    // -> DELAY is on, the comb's ring after the envelope ends (v1.14.0 left it out, so a host
    // trimming an offline render to the reported tail could cut the ringing off). v1.15.0: while
    // the echo is on, its repeats after that (decision D8; the chorus adds only milliseconds):
    // until they are under -120 dBFS for the current FEEDBACK and TIME, at the slowest tempo with
    // SYNC on (Echo::tailSeconds(); up to Echo::maxTailSeconds, more than D8's 10 s at long
    // FEEDBACK settings, see Echo.h). From v1.16.1 it is what the loop holds now: the tail ends
    // when the echo is silent, and the bound is reported only before any audio has been processed.
    double getTailLengthSeconds() const override;

    // v1.11.0, region C (presets): the 46 factory presets are the host's program list. The current
    // program is the factory preset loaded last, remembered with the session (PresetManager.h, .cpp); 0
    // when there is none, as JUCE needs an index.
    int getNumPrograms() override                         { return PresetManager::numFactoryPresets; }
    int getCurrentProgram() override                      { return juce::jmax (0, presetManager.getCurrentProgramIndex()); }
    void setCurrentProgram (int index) override           { presetManager.requestFactory (index); }
    const juce::String getProgramName (int index) override { return PresetManager::getFactoryName (index); }
    void changeProgramName (int, const juce::String&) override {}   // the factory names are fixed

    /** Counts the sessions and presets loaded: the pattern row clears its undo
        history when it changes, so UNDO never writes an old sound's pattern onto a new one. */
    int getStateLoadCount() const noexcept                { return session.getLoadCount(); }

    /** Presets: the factory bank, the user folder, loading and saving (message thread). */
    PresetManager& getPresetManager() noexcept            { return presetManager; }

    /** v1.18.2: A/B compare, two versions of the sound and the loudness match (state/AbSnapshots.h).
        Message thread. Kept while the processor lives, never saved. */
    AbSnapshots& getAbSnapshots() noexcept                { return abSnapshots; }

    /** v1.18.2: Record what you play (plugin/Recorder.h). Only the Standalone has one: nullptr in a
        plug-in, which never records. */
    Recorder* getRecorder() noexcept                      { return recorder.get(); }

    /** The session as A/B compare compares sounds: getStateInformation() without an embedded sample's text. */
    void getSoundForComparison (juce::MemoryBlock& destData)   { session.save (destData, false); }

    void getStateInformation (juce::MemoryBlock& destData) override        { session.save (destData); }
    void setStateInformation (const void* data, int sizeInBytes) override  { session.load (data, sizeInBytes); updateLatency(); }

    /**
        Reports the CHARACTER stage's latency to the host: 60 samples while its MIX is
        above 0, else 0 (the stage is skipped, as in v1.12). Message thread: prepareToPlay, a
        session load and a 10 Hz timer call it. The timer, rather than the parameter's listener,
        because a host can automate MIX from its audio thread, and telling the host about new
        latency (a VST3 restartComponent) must not happen there.
    */
    void updateLatency();

    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }

    static constexpr int numVoices = 16;

    //==========================================================================
    // Output soft clipper (applied after the output gain). Below the knee the
    // signal passes through untouched; above it, it bends smoothly towards the
    // ceiling and can never exceed it. Stateless, so no latency and no pumping.
    //
    // The bend is a tanh-like rational curve, u (27 + u^2) / (27 + 9 u^2), which
    // has slope 1 at the knee, rises monotonically and meets the ceiling with
    // zero slope at u = 3 (an input of about +4.5 dBFS), staying there above.
    // It costs a few multiplies and one divide: about 4 ns per clipped sample
    // with MSVC, against about 16 ns for std::tanh.
    static constexpr float softClipKnee    = 0.50118723f;   // -6 dBFS
    static constexpr float softClipCeiling = 0.89125094f;   // -1 dBFS

    static float softClip (float x) noexcept
    {
        const float magnitude = std::abs (x);
        if (magnitude <= softClipKnee)
            return x;

        constexpr float range = softClipCeiling - softClipKnee;
        const float u    = juce::jmin ((magnitude - softClipKnee) / range, 3.0f);
        const float bend = u * (27.0f + u * u) / (27.0f + 9.0f * u * u);   // 0..1
        return x < 0.0f ? -(softClipKnee + range * bend) : softClipKnee + range * bend;
    }

    //==========================================================================
    // Per-voice state for the visualisers. Written once per block on the audio
    // thread (relaxed atomic stores), read by the editor's timer. Fields may be
    // from neighbouring blocks, which is fine for display.
    struct VoiceView
    {
        std::atomic<bool>  active { false };
        std::atomic<float> level { 0.0f };
        std::atomic<float> frequencyHz { 0.0f };
        std::atomic<float> secondsSinceOn { 0.0f };
        std::atomic<float> secondsSinceOff { -1.0f };
        std::atomic<float> samplePosition { -1.0f };   // 0..1 while playing the sample, else -1
        std::array<std::atomic<float>, VoiceInfo::maxShownGrains> grainPositions;   // 0..1 per sounding grain, else -1
        std::array<std::atomic<float>, VoiceInfo::maxShownGrains> grainPans;    // v1.16.5: -1..1 per grain
        std::array<std::atomic<float>, VoiceInfo::maxShownGrains> grainSizes;   // v1.16.5: seconds per grain
        std::atomic<float> grainHead { -1.0f };         // v1.16.5: the scan head 0..1 while a cloud plays, else -1
        std::atomic<bool>  playingRandom { false };
        std::atomic<int>   note { -1 };                 // the MIDI note it plays, else -1 (the voice lights)
        std::array<std::atomic<float>, VoiceInfo::randomSteps> randomLevels;   // valid while playingRandom

        VoiceView()
        {
            for (auto& g : grainPositions) g.store (-1.0f);
            for (auto& g : grainPans)      g.store (0.0f);
            for (auto& g : grainSizes)     g.store (0.0f);
            for (auto& l : randomLevels)   l.store (0.0f);
        }
    };

    const std::array<VoiceView, numVoices>& getVoiceViews() const noexcept { return voiceViews; }

    //==========================================================================
    // Step sequencer (see StepSequencer.h for the engine and its timing model)

    /** How the keyboard and the sequencer share the synth (the Sequencer Mode parameter). */
    using SequencerMode = MidiRouter::SequencerMode;

    /** Reads a step of the pattern. Any thread. */
    StepSequencer::Step getSequencerStep (int index) const noexcept   { return sequencer.getStep (index); }

    /**
        Edits a step of the pattern. Message thread: besides the lock-free
        store, it tells the host the plugin state changed so the project is
        marked as modified.
    */
    void setSequencerStep (int index, const StepSequencer::Step& step);

    /** Writes every step that differs from `pattern`, then tells the host once (the
        pattern tools, undo and ENTER). Message thread. */
    void setSequencerPattern (const StepSequencer::Pattern& pattern);

    /**
        ENTER: while armed, every keyboard note-on is also queued for the editor, which
        writes it into the step being entered. Message thread arms and reads; the audio thread
        only pushes (lock-free, dropped when the queue is full).
    */
    void setNoteEntryArmed (bool armed) noexcept     { router.setNoteEntryArmed (armed); }
    bool popEnteredNote (int& note, int& velocity) noexcept   { return router.popEnteredNote (note, velocity); }

    /** Step keys: queue a step's note to play (velocity 1-127) or release (0) at the next block. Message thread. */
    bool playStepKey (int note, int velocity) noexcept   { return router.pushStepKey (note, velocity); }

    /** Step that most recently started, or -1 while the sequencer's clock is stopped (RUN runs it,
        and so does ARP while it has notes, v1.18.3). Any thread. */
    int getSequencerPlayhead() const noexcept   { return sequencer.getCurrentStep(); }

    /** The modulation's state for the MODULATION panel: LFO phase and value, bend and wheel positions. Any thread. */
    const Modulation& getModulation() const noexcept;

    /** The echo's time in ms for the current settings (SYNC's division at the tempo the
        last block played at, or TIME), for the FX page's readout and repeats strip. Editor thread. */
    float getEchoDelayMs() const noexcept;

    /** Tempo the sequencer followed in the last block (host or internal), for display. */
    float getSequencerTempo() const noexcept    { return router.getSequencerTempo(); }

    /** Semitones Transpose mode shifts the pattern by now (0 in the other modes), for display. */
    int getSequencerTranspose() const noexcept  { return router.getSequencerTranspose(); }

    /** CHORD: the chord sounding now, for the header (v1.16.2; lock-free). */
    MidiRouter::ChordShown getChordShown() const noexcept   { return router.getChordShown(); }
    int getHeldKeys (std::array<int, 16>& held) const noexcept   { return router.getHeldKeys (held); }   // v1.18.2

    /** ARP (v1.18.3): whether it takes the keys: switched on, and not paused by ENTER. Any thread. */
    bool isArpOn() const noexcept   { return parameters.arp->getIndex() > 0 && ! router.isNoteEntryArmed(); }
    /** ARP (v1.18.3): the pool in the header's order and the note sounding. Any thread, lock-free. */
    ArpSource::Shown getArpShown() const noexcept       { return router.getArpShown(); }
    /** ARP: the note step `index` (0..15) played, or held on by a tie, since step 1 last came round; -1 = none. */
    int getArpStepNote (int index) const noexcept       { return router.getArpStepNote (index); }

    /** MIDI learn (v1.16.2): the editor arms, forgets and marks through this. */
    MidiLearn& getMidiLearn() noexcept           { return midiLearn; }

    /** True when the last block was clocked by the host transport rather than the internal tempo. */
    bool isSequencerFollowingHost() const noexcept   { return router.isSequencerFollowingHost(); }

    //==========================================================================
    // Sample (played by the Sample and Granular sources, v1.5.0). One sample
    // per instance; a built-in pad until a file is loaded. See SampleData.h
    // for how a file is prepared and SampleSlot.h for the lock-free hand-off.

    /** What the editor shows about the sample. */
    using SampleStatus = SessionState::SampleStatus;

    /**
        Message thread. Starts loading a WAV, AIFF or FLAC file in the
        background; the sample switches once it's ready. A newer request
        supersedes an older one that hasn't finished.
    */
    void loadSampleFileAsync (const juce::File& file)   { session.loadSampleFileAsync (file); }

    /** Any thread except the audio thread. Loads now; on failure the current sample stays and `error` says why. */
    bool loadSampleFile (const juce::File& file, juce::String& error)   { return session.loadSampleFile (file, error); }

    /** Any thread except the audio thread. Goes back to the built-in pad. */
    void useDefaultSample()                       { session.useDefaultSample(); }

    /** Message thread (or any thread except the audio thread). */
    SampleStatus getSampleStatus() const          { return session.getSampleStatus(); }

    /**
        Message thread. Frees samples that were replaced while notes still played them, once
        those notes have ended. A load and stopping the audio do this too; the editor's timer
        calls it so that memory comes back without waiting for either.
    */
    void freeReplacedSamples()                    { session.getSampleSlot().collectGarbage(); }

    /** Replaced samples still waiting to be freed (for tests). */
    int getNumRetiredSamples() const              { return session.getSampleSlot().getNumRetired(); }

    /** Calls `fn (const SampleData*)` with the current sample, safely against a concurrent load. Not for the audio thread. */
    template <typename Fn>
    auto withCurrentSample (Fn&& fn) const   { return session.getSampleSlot().withCurrent (std::forward<Fn> (fn)); }

    /** How many times getStateInformation() has had to base64-encode an embedded sample (for tests). */
    int getNumEmbeddedSampleEncodes() const noexcept   { return session.getNumEmbeddedSampleEncodes(); }

    //==========================================================================
    // CHOP's pattern: 16 steps, saved with the session, not host parameters. From
    // v1.13.0 each step has a depth, 0..15 (ChopSettings).

    /** Any thread except the audio thread. Sounding voices pick it up at their next cycle. */
    void setChopStep (int step, bool chopped) noexcept   { setChopDepth (step, chopped ? ChopSettings::maxDepth : 0); }

    /** Step 0..15 to depth 0..15 (clamped). Any thread except the audio thread. */
    void setChopDepth (int step, int depth) noexcept;

    /** All 16 depths at once (a preset, a reset). Any thread except the audio thread. */
    void setChopDepths (ChopSettings::Depths depths) noexcept   { chopDepths.store (depths); }

    /** The 16 depths, step k in bits 4k..4k+3. */
    ChopSettings::Depths getChopDepths() const noexcept   { return chopDepths.load(); }

    /** The nearest on/off pattern, bit k = step k chopped (depth 8 or more). */
    juce::uint16 getChopPattern() const noexcept   { return ChopSettings::toPattern (chopDepths.load()); }

    //==========================================================================
    // v1.12.0 "Fourier": CUSTOM's 32 harmonics and the drawn cycle, saved with the session,
    // not host parameters. Any thread except the audio thread.

    HarmonicSpectrum getHarmonicSpectrum() const                { return fourier.getSpectrum(); }

    /** New levels and phases (sanitised): the voices pick them up at their next block, and the host is told the session changed. */
    void setHarmonicSpectrum (const HarmonicSpectrum& spectrum);

    std::optional<FourierState::Drawing> getCycleDrawing() const   { return fourier.getDrawing(); }

    /** A drawn cycle and the spectrum analysed from it, stored together; or no drawing (std::nullopt) and the spectrum. */
    void setCycleDrawing (const std::optional<FourierState::Drawing>& drawing, const HarmonicSpectrum& spectrum);

    /** Moves whenever the spectrum or the drawing changes (views repaint when it does). */
    int getFourierVersion() const noexcept                       { return fourier.getVersion(); }

    //==========================================================================
    // Scope data: audio thread writes, editor timer (message thread) reads.
    static constexpr int scopeFifoSize = 1 << 15;   // ~0.7 s at 48 kHz

    /** Message thread only. Copies up to maxFrames stereo frames; returns how many. */
    int drainScope (float* destLeft, float* destRight, int maxFrames) noexcept;

    //==========================================================================
    // v1.17.3: the SHAPE strip's HEARD trace, one cycle of the lowest sounding Oscillator or
    // Random voice after RING, the envelope, DRIVE and the FILTER (HeardCycle.h).

    /** v1.18.2: who wants the tap. It runs while any of them does (the wishes are ORed). */
    enum class HeardWish { shape = 1, slow = 2, visualizer = 4 };   // visualizer: v1.18.4

    /** Message thread: the editor wants the tap while SHAPE is shown, and while the scope's SLOW is on
        (v1.18.2), and while the Standalone's visualizer is open (v1.18.4). With no wish left, no voice taps. */
    void setHeardCycleWanted (HeardWish who, bool wanted) noexcept
    {
        if (wanted) heardWishes.fetch_or (static_cast<int> (who), std::memory_order_relaxed);
        else        heardWishes.fetch_and (~static_cast<int> (who), std::memory_order_relaxed);
    }

    /** SHAPE's wish (the tests and benchmarks turn the tap on and off with this). */
    void setHeardCycleWanted (bool wanted) noexcept   { setHeardCycleWanted (HeardWish::shape, wanted); }

    /** True while any wish stands. */
    bool isHeardCycleWanted() const noexcept   { return heardWishes.load (std::memory_order_relaxed) != 0; }

    /** Message thread: copies the newest cycle into `dest` if one arrived; returns true then. One
        reader only (it takes the frame): the editor reads once a tick for SHAPE, SLOW and the visualizer. */
    bool readHeardCycle (HeardCycle::Frame& dest) noexcept   { return heardCycle.read (dest); }

private:
    void pushScope (const float* left, const float* right, int numFrames) noexcept;

    /** Audio thread, before the voices render: names the lowest sounding Oscillator or Random
        voice as the HEARD tap's owner, or none (then a voice starting in the block claims it). */
    void updateHeardTap() noexcept;

    HeardCycle heardCycle;
    std::atomic<int> heardWishes { 0 };   // HeardWish bits

    std::unique_ptr<Recorder> recorder;   // v1.18.2, Standalone only (made in the constructor)
    bool heardTapGiven = false;   // audio thread: the voices hold the tap

    // Stereo frames, interleaved L/R: index i of the FIFO lives at 2i and 2i + 1.
    juce::AbstractFifo scopeFifo { scopeFifoSize };
    std::array<float, 2 * (std::size_t) scopeFifoSize> scopeRing {};

    MidiLogger  midiLogger;
    juce::int64 samplesProcessed = 0;

    /** The synth and its voices, the modulation, CHARACTER and the effects (NeonSynthProcessor.cpp).
        Made in the constructor, before the router that plays the synth. */
    struct Engine;
    std::unique_ptr<Engine> engine;
    std::array<VoiceView, numVoices> voiceViews;

    void publishVoiceViews() noexcept;

    StepSequencer sequencer;
    MidiRouter    router;   // plays the sequencer and the engine's synth (set up in the constructor)

    /** The sequencer's and HOLD's parameters for the router, read once per block. Audio thread. */
    MidiRouter::Controls routerControls() const noexcept;

    /** CHOP's depths (ChopSettings::Depths). Written by the editor, read once per block; lock-free. */
    std::atomic<ChopSettings::Depths> chopDepths { ChopSettings::defaultDepths };
    static_assert (std::atomic<ChopSettings::Depths>::is_always_lock_free, "the audio thread reads CHOP's depths without a lock");

    juce::AudioProcessorValueTreeState apvts;
    Parameters    parameters { apvts };            // after apvts, whose parameters it looks up
    PresetManager presetManager { *this, apvts };   // after apvts, whose state it listens to
    MidiLearn     midiLearn { *this, apvts };       // after apvts, whose state keeps the mapping
    AbSnapshots   abSnapshots { *this, presetManager };   // after presetManager, which takes and restores its snapshots

    static constexpr int latencyCheckHz = 10;   // how often the timer compares MIX with the reported latency
    void timerCallback() override   { updateLatency(); }

    /** v1.15.0 "Space": the effects on the summed voices (in Engine), chorus -> echo -> reverb, after
        the tremolo and before GAIN; each skipped while its MIX is 0. */
    void updateEffects (double bpm) noexcept;
    EchoSettings echoSettings() const noexcept;   // the echo's parameters, as Echo takes them
    ReverbSettings reverbSettings() const noexcept;   // the reverb's parameters, as FdnReverb takes them
    std::atomic<double> lastBlockBpm { 0.0 };     // the tempo of the last block (0: none yet), see getEchoDelayMs()
    bool effectsActive() const noexcept;

    /** The end of the chain: the effects (when on), GAIN and the soft clipper. A mono bus runs it
        on a stereo copy and is given the sum (decision D9), in chunks of effectsScratch's size. */
    void renderOutputStage (juce::AudioBuffer<float>& buffer, int numSamples) noexcept;
    void softClipChannels (float* const* channels, int numChannels, int numSamples) noexcept;
    juce::AudioBuffer<float> effectsScratch;   // 2 channels, allocated in prepareToPlay
    static constexpr int effectsScratchSamples = 512;

    juce::SmoothedValue<float> outputGain { 1.0f };
    static constexpr double outputGainGlideSeconds = 0.02;   // GAIN glides over 20 ms, so automating it doesn't zipper

    /** v1.18.2: A/B compare's loudness match, the very end of the chain (after the clipper; it only
        ever lowers the level). At 1, B empty or the quieter slot heard, it is not applied at all. */
    juce::SmoothedValue<float> abTrim { 1.0f };
    static constexpr double abTrimGlideSeconds = 0.05;

    /** CUSTOM's harmonics, the drawn cycle and their wavetables. */
    FourierState fourier;

    // The session and its sample; after apvts, the sequencer, chopDepths and fourier, which it saves and restores.
    SessionState session { *this, apvts, sequencer, chopDepths, fourier };
    const SampleData* blockSample = nullptr;   // audio thread: the sample for the current block

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NeonSynthProcessor)
};
