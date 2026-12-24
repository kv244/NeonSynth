// NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
// SPDX-License-Identifier: AGPL-3.0-only
// Licensed under the GNU Affero General Public License v3; see LICENSE.

#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include "sequencer/StepSequencer.h"
#include "plugin/ArpSource.h"
#include "plugin/Chord.h"
#include "plugin/Harmony.h"

class PlayingSynthesiser;   // MidiRouter.cpp includes it: the synth includes the voice (v1.17.2)

/**
    Builds the MIDI the synth plays each block (moved out of NeonSynthProcessor):
    the keyboard's input, moved to its own channel and filtered by the sequencer mode, HOLD's
    kept-back note-offs, and the step sequencer's events, clocked by the host's transport or by
    the internal clock. With ARP on (v1.18.3) the keyboard gives the sequencer its notes. It also keeps ENTER's queue of keyboard notes for the editor, and the
    step keys' queue the other way, from the editor's computer keyboard to the synth.

    The processor reads its parameters into Controls once per block and hands them over, so
    the router can be driven on its own (RouterTests) with no processor, host or APVTS.
    Everything here runs on the audio thread except setNoteEntryArmed(), popEnteredNote(),
    pushStepKey() and the two getters for display, which are lock-free.
*/
class MidiRouter
{
public:
    /** How the keyboard and the sequencer share the synth (the Sequencer Mode parameter). */
    enum class SequencerMode
    {
        layer,      ///< sequencer and keyboard both play
        replace,    ///< sequencer plays, keyboard notes are ignored
        transpose   ///< the pattern plays only while a key is held, shifted by (key - C4)
    };

    /** Keyboard input is played on this channel; the sequencer has StepSequencer::midiChannel (16). */
    static constexpr int keyboardChannel = 1;
    static_assert (keyboardChannel != StepSequencer::midiChannel);

    /** The step keys (the computer keyboard auditioning the pattern's steps) play on this channel,
        so a held step key is never cut off by a keyboard or sequencer note of the same pitch. */
    static constexpr int stepKeyChannel = StepSequencer::stepKeyChannel;
    static_assert (stepKeyChannel != keyboardChannel && stepKeyChannel != StepSequencer::midiChannel);

    /** Notes are transposed relative to this key in Transpose mode (C4). */
    static constexpr int transposeReferenceNote = 60;

    /** The sequencer's tempo (BPM) until the parameters say otherwise: the Sequencer Tempo parameter's default. */
    static constexpr float defaultTempo = 120.0f;

    /** This block's settings, read from the parameters by the processor. */
    struct Controls
    {
        bool sequencerOn = false;                            ///< Sequencer On (RUN)
        SequencerMode sequencerMode = SequencerMode::layer;  ///< Sequencer Mode (only used while the sequencer is on)
        bool hold = false;                                   ///< HOLD
        bool sync = true;                                    ///< Sequencer Sync: follow the host's transport when it has one
        float tempo = defaultTempo;                           ///< Sequencer Tempo, BPM, for the internal clock
        StepSequencer::Rate rate = StepSequencer::Rate::sixteenth;
        float swing = 0.0f;
        float gate = StepSequencer::defaultGate;
        int length = StepSequencer::numSteps;
        double sampleRate = 44100.0;                         ///< the processor's, for the internal clock

        // v1.16.2 CHORD: the chord a keyboard key plays, and what it needs to build one.
        Chord::Type chord = Chord::Type::off;                ///< Off: one key, one note (v1.16.1's path)
        int key = 0;                                         ///< Sequencer Key, for Diatonic
        StepSequencer::Scale scale = StepSequencer::Scale::off;   ///< Sequencer Scale, for Diatonic
        int voiceLimit = 16;                                 ///< VOICES: a chord's top notes beyond it drop
        bool chordSteps = false;                             ///< CHORD STEPS: the sequencer's steps and the step keys play chords too

        // v1.18.3 ARP (see "Arpeggiator" below).
        Arpeggiator::Order arp = Arpeggiator::Order::off;    ///< Off: the steps play their own notes
        int arpOctaves = 1;                                  ///< 1..4
    };

    /** The chord sounding now, for the header (CHORD; message thread reads, lock-free). */
    struct ChordShown
    {
        Chord::Type type = Chord::Type::off;   ///< off: no chord sounding
        Chord::Notes notes;                    ///< every note the chord has, bottom up
        int played = 0;                        ///< how many of them sound; the rest dropped (VOICES)
        bool silent = false;                   ///< v1.18.2: SCALE on and a note outside it, so nothing sounds
    };
    ChordShown getChordShown() const noexcept;

    /** v1.18.2: the keyboard keys held now (MIDI in and the on-screen keys, with the ones HOLD
        latches; not the sequencer's), bottom up, at most `held.size()`. Returns how many. The
        header names them with CHORD Off and FIND looks for their scales. Lock-free, any thread. */
    int getHeldKeys (std::array<int, 16>& held) const noexcept;

    /** ARP, for the editor: the pool and the note sounding, and the note a step played in this
        pass (-1 = none). Lock-free, any thread. */
    ArpSource::Shown getArpShown() const noexcept          { return arp.getShown(); }
    int getArpStepNote (int index) const noexcept          { return arp.getStepNote (index); }

    /** The router plays `sequencer` and tells `synth` about keys HOLD lets go of; both must outlive it. */
    MidiRouter (StepSequencer& sequencerToPlay, PlayingSynthesiser& synthToPlay) noexcept
        : sequencer (sequencerToPlay), synth (synthToPlay) {}

    /** Call from prepareToPlay() (message thread), after the sequencer's own prepare(). The MIDI
        reservation for playing is made here, sized for blocks of up to `maximumBlockSize` samples. */
    void prepare (int maximumBlockSize = 512);

    /** Processor reset: the next key that starts the arp's own clock begins the chance and Random draws
        again, so a render from a reset repeats. Patterns without ARP seed theirs at every start anyway. */
    void restartDraws() noexcept                                { drawsRestart = true; }

    /** Bytes reserved for the playing MIDI by the last prepare() (for tests). */
    size_t getPlayMidiCapacity() const noexcept                 { return playMidiCapacity; }

    /** The most bytes one block has needed for playing MIDI so far (for tests). */
    size_t getPlayMidiHighWater() const noexcept                { return playMidiHighWater.load (std::memory_order_relaxed); }

    /**
        Builds the MIDI the synth will play this block: keyboard input filtered
        by the sequencer mode, plus the sequencer's own events. Audio thread.
        `playHead` may be null (no host transport: the internal clock plays).
    */
    const juce::MidiBuffer& buildPlayMidi (const juce::MidiBuffer& input, int numSamples,
                                           const Controls& controls, juce::AudioPlayHead* playHead) noexcept;

    /**
        ENTER: while armed, every keyboard note-on is also queued for the editor, which
        writes it into the step being entered. Message thread arms and reads; the audio thread
        only pushes (lock-free, dropped when the queue is full).
    */
    void setNoteEntryArmed (bool armed) noexcept     { noteEntryArmed.store (armed, std::memory_order_relaxed); }
    bool isNoteEntryArmed() const noexcept           { return noteEntryArmed.load (std::memory_order_relaxed); }
    bool popEnteredNote (int& note, int& velocity) noexcept;

    /**
        Step keys: the editor queues a step's note as a key goes down (velocity 1-127) and again
        as it comes up (velocity 0). The next block plays them at its first sample on
        stepKeyChannel, in every sequencer mode, running or not, and past HOLD and ENTER: a step
        key is a pad, not a keyboard key. Message thread only (one writer); lock-free. Returns
        false, and queues nothing, when the queue is full.
    */
    bool pushStepKey (int note, int velocity) noexcept;

    /** Tempo the sequencer followed in the last block (host or internal), for display. */
    float getSequencerTempo() const noexcept    { return sequencerTempo.load (std::memory_order_relaxed); }

    /** True when the last block was clocked by the host transport rather than the internal tempo. */
    /** Semitones the pattern was shifted by in the last block: Transpose mode with a key down, else 0. */
    int getSequencerTranspose() const noexcept   { return sequencerTranspose.load (std::memory_order_relaxed); }

    bool isSequencerFollowingHost() const noexcept   { return sequencerFollowsHost.load (std::memory_order_relaxed); }

private:
    StepSequencer& sequencer;
    PlayingSynthesiser& synth;

    /*  Arpeggiator (v1.18.3). While ARP is on, keyboard note-ons go to its pool in place of the
        synth, in every mode, and the sequencer's steps play the pool's notes (ArpSource). The block
        is played in pieces: the sequencer runs up to a key's sample, the pool changes, and it runs
        on, so the result is the same whatever the block size.

        The clock is RUN's while RUN is on. Off, the arp runs it while the pool has notes: on the
        host's beat while a synced host plays, otherwise on the internal clock, from beat 0 at the
        key that filled the pool. When the host then starts, time moves to its beat and nothing
        sounding is cut. ENTER pauses the arp: it takes the keys to write steps. */
    ArpSource arp;
    Arpeggiator::Keys arpKeys;      // always kept up to date, so ARP switched on finds the keys held
    bool wasArping = false;
    bool arpClockRunning = false;   // the internal clock is running for the arp
    int arpPosition = 0;            // the block is played up to here
    bool drawsRestart = false;      // see restartDraws()

    /** The musical time this block starts at, and what the host says about it. */
    struct Clock
    {
        StepSequencer::Transport transport;   ///< the host's, when followsHost
        bool followsHost = false;             ///< SYNC is on and the host gives a position and a tempo
        double hostTempo = 0.0;               ///< SYNC is on: the host's tempo, 0 = it gives none
        juce::AudioPlayHead* playHead = nullptr;
    };
    static Clock readHostClock (const Controls& controls, juce::AudioPlayHead* playHead) noexcept;

    void startArp (const Controls& controls) noexcept;
    void stopArp (const Controls& controls) noexcept;
    void updateArpPool (int position, const Controls& controls) noexcept;
    void playArpUntil (int position, const Controls& controls, const Clock& clock) noexcept;
    void seedArpFromHost (const Clock& clock, double sampleRate) noexcept;
    void releaseSequencer (const Controls& controls) noexcept;

    // CHORD (v1.16.2). Newest key wins: a key down releases the sounding chord and plays its
    // own; letting go of that key ends it. Keys pressed while CHORD was on are tracked, so their
    // note-offs end the chord rather than reach the synth (a released old root could otherwise
    // stop a note the new chord shares). Off, nothing here runs.
    std::array<bool, (size_t) StepSequencer::numMidiNotes> chordKeysDown {};
    // v1.18.3: those of them whose own plain note sounds as well (CHORD changed while HOLD kept
    // the key): the key's note-off ends that note too (issue 176).
    std::array<bool, (size_t) StepSequencer::numMidiNotes> plainKeysDown {};
    int chordRoot = -1;                 // the key whose chord sounds, -1 = none
    Chord::Notes chordSounding;         // the notes sent to the synth for it
    Chord::Notes lastChord;             // the chord before, for GLIDE (each note slides from its counterpart)
    // v1.17.0: which key's polyphonic pressure each pitch follows, -1 = none recorded. A chord's
    // notes follow its root (also after the key is up: the pedal or the release still sounds
    // them) until a newer chord or note takes the pitch; a plain note follows its own key.
    std::array<int, (size_t) StepSequencer::numMidiNotes> pressureOwner {};
    void releasePressureOwnership (int key) noexcept;
    std::atomic<juce::uint64> chordShown { 0 };   // packed ChordShown (see the .cpp)
    void chordKeyDown (int root, juce::uint8 velocity, int position, const Controls& controls) noexcept;
    void chordKeyUp (int key, int position) noexcept;
    /** This key has no note of its own sounding, and its pitch is one of the sounding chord's: the
        chord ends it, not the key's note-off (issue 194: the key was the arp's when it went down). */
    bool isOnlyTheChords (int key) const noexcept;
    void releaseChord (int position) noexcept;
    void publishChord (Chord::Type type, const Chord::Notes& notes, int played, bool silent = false) noexcept;

    // v1.18.2: the keyboard keys down (and latched by HOLD), for getHeldKeys(). The audio thread
    // keeps the bits and publishes them once a block.
    std::array<juce::uint64, 2> keysDown {};
    std::array<std::atomic<juce::uint64>, 2> keysDownShown {};
    void setKeyDown (int note, bool down) noexcept
    {
        const auto bit = (juce::uint64) 1 << (note & 63);
        auto& word = keysDown[(size_t) ((note >> 6) & 1)];
        word = down ? (word | bit) : (word & ~bit);
    }
    // CHORD STEPS (v1.17.0): chords on the sequencer's notes (channel 16) and the step keys
    // (stepKeyChannel). Unlike the keyboard these are polyphonic, and their notes overlap (a gate
    // of 100%, swing, a slide), so each root's chord is kept, and each pitch counts the chords
    // that hold it: a note-off reaches the synth only when the last chord holding that pitch ends,
    // so a note two neighbouring chords share is not cut off by the older one. With CHORD STEPS
    // off and nothing left sounding, none of this runs and both paths are v1.16.5's.
    struct StepChords
    {
        std::array<Chord::Notes, (size_t) StepSequencer::numMidiNotes> byRoot {};   // the notes each sounding root plays
        std::array<juce::uint8, (size_t) StepSequencer::numMidiNotes> holders {};   // chords holding each pitch
        std::array<bool, (size_t) StepSequencer::numMidiNotes> silenced {};          // v1.18.2: roots kept silent (SCALE)
        int busy = 0;        // roots sounding or kept silent: 0 = nothing to track
        int lastRoot = -1;   // the root started last, for a slide (its chord slides into the next)
        void reset() noexcept { byRoot = {}; holders = {}; silenced = {}; busy = 0; lastRoot = -1; }
    };
    StepChords sequencerChords, stepKeyChords;
    std::array<bool, (size_t) StepSequencer::numMidiNotes> plainStepKeysDown {};   // v1.18.3: step keys whose single note sounds
    juce::MidiBuffer sequencerMidi;     // the sequencer's own events, before CHORD STEPS; capacity reserved in prepare()
    enum class ShownBy { keyboard, sequencer, stepKey };
    ShownBy shownBy = ShownBy::keyboard;   // which path published the chord on the header
    int shownRoot = -1;                    // its root (the step keys clear the header when it comes up)
    /** One note-on or note-off on a step path; false when it is not a chord's and must pass as it is. */
    bool playStepChordEvent (StepChords& chords, int channel, bool isNoteOn, int root, juce::uint8 velocity, int position,
                             const Controls& controls, bool slide) noexcept;
    void releaseStepChord (StepChords& chords, int channel, int root, int position) noexcept;
    void playSequencer (int numSamples, const Controls& controls, const Clock& clock, SequencerMode mode) noexcept;
    void playSequencerChords (int numSamples, const StepSequencer::Transport& transport,
                              const StepSequencer::Settings& settings, const Controls& controls) noexcept;
    /** Passes sequencerMidi on to playMidi, `offset` samples later, its notes through playStepChordEvent(). */
    void forwardSequencerMidi (int offset, const Controls& controls) noexcept;
    static StepSequencer::Settings sequencerSettings (const Controls& controls) noexcept;

    /** A keyboard note-off that reaches the router (a key, or HOLD letting go of one). */
    void keyboardNoteOff (int note, int position) noexcept;

    /** Keeps the list of held keys up to date (Transpose mode). */
    void trackHeldKey (int note, bool isDown) noexcept;

    // HOLD: keyboard note-offs kept back while it is on, sent when it goes off.
    std::array<bool, (size_t) StepSequencer::numMidiNotes> notesHeldByHold {};   // keyboard notes whose note-off HOLD is keeping back
    bool wasHolding = false;
    void releaseHeldNotes (SequencerMode mode) noexcept;

    juce::MidiBuffer playMidi;                 // keyboard + sequencer events for the synth; capacity reserved in prepare()
    size_t playMidiCapacity = 0;               // the reservation made by prepare() (message thread)
    std::atomic<size_t> playMidiHighWater { 0 };   // the most bytes a block has needed (audio thread writes)
    // The internal clock: the beat at the last tempo change or restart, the samples
    // since then and the tempo in force, so the position is one multiplication, not a running sum.
    double       internalBeatOrigin = 0.0;
    juce::int64  internalSamples    = 0;
    double       internalTempo      = 0.0;
    double internalBeatAt (juce::int64 samples, double sampleRate) const noexcept
    {
        return internalBeatOrigin + (double) samples * internalTempo / (60.0 * sampleRate);
    }
    /** The internal clock goes on from the beat reached at TEMPO, or at `hostTempo` when it is above 0 (the arp's clock). */
    void followInternalTempo (const Controls& controls, double hostTempo) noexcept;
    void restartInternalClock() noexcept   { internalBeatOrigin = 0.0; internalSamples = 0; internalTempo = 0.0; }
    bool   wasSequencerOn = false;
    static constexpr size_t maxHeldKeys = 16;  // keys tracked at once; a 17th forgets the oldest
    std::array<int, maxHeldKeys> heldKeys {};  // Transpose mode: keys currently down, most recent last
    int    numHeldKeys = 0;

    // ENTER's queue of keyboard notes (note in the low byte, velocity in the next).
    std::atomic<bool> noteEntryArmed { false };
    static constexpr int enteredNotesCapacity = 64;   // far more notes than anyone plays between two editor timer ticks
    juce::AbstractFifo enteredNotesFifo { enteredNotesCapacity };
    std::array<juce::uint16, (size_t) enteredNotesCapacity> enteredNotes {};
    void pushEnteredNote (int note, int velocity) noexcept;

    // The step keys' queue (editor to audio), packed like ENTER's; velocity 0 is a release.
    static constexpr int stepKeysCapacity = 256;   // a key down and up is two entries; far more than a block can gather
    juce::AbstractFifo stepKeysFifo { stepKeysCapacity };
    std::array<juce::uint16, (size_t) stepKeysCapacity> stepKeyEvents {};
    void playStepKeys (const Controls& controls) noexcept;
    std::atomic<float> sequencerTempo { defaultTempo };
    std::atomic<bool>  sequencerFollowsHost { false };
    std::atomic<int>   sequencerTranspose { 0 };   // v1.18.3, for display

    JUCE_DECLARE_NON_COPYABLE (MidiRouter)
};
